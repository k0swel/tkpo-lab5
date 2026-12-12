#include "../include/application.hpp"

#include "../../beautiful_console/console.hpp"
#include "../../asyncio/include/asyncio.hpp"
#include "../../rabbitmq/include/rabbitmq.hpp"
#include "../../phone/include/phone.hpp"
#include "../../phone/include/repository/phone_repository.hpp"
#include "../../phone/include/errors.hpp"
#include "../../phone/rabbitmq_handlers/include/handlers.hpp"

#include <ev.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <exception>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <utility>

using str = std::string;
using json = nlohmann::json;

// These objects are shared with the existing Phone and RabbitMQ implementation.
Console console;
struct ev_loop* loop_ev = EV_DEFAULT;
Asyncio loop(loop_ev);
std::unique_ptr<RabbitMQClient> mq_client;
PhoneRepository repository;
std::optional<Phone> my_phone = std::nullopt;

namespace {

constexpr const char* RABBITMQ_URI = "amqp://10.0.0.2:5672";

const char* ascii_art = R"(
 _       _            _                            _            _          
| |_ ___| | ___ _ __ | |__   ___  _ __   ___    __| | _____   _(_) ___ ___ 
| __/ _ \ |/ _ \ '_ \| '_ \ / _ \| '_ \ / _ \  / _` |/ _ \ \ / / |/ __/ _ \
| ||  __/ |  __/ |_) | | | | (_) | | | |  __/ | (_| |  __/\ V /| | (_|  __/
 \__\___|_|\___| .__/|_| |_|\___/|_| |_|\___|  \__,_|\___| \_/ |_|\___\___|
               |_|                                                         )";

str ReadNonEmpty(const str& prompt) {
    while (true) {
        str value = console.Read(prompt);
        if (!value.empty()) {
            return value;
        }
        console.PrintError("Поле не может быть пустым.");
    }
}

double ReadPositiveDouble(const str& prompt) {
    while (true) {
        const str input = console.Read(prompt);
        try {
            std::size_t parsed = 0;
            const double value = std::stod(input, &parsed);
            if (parsed == input.size() && std::isfinite(value) && value > 0.0) {
                return value;
            }
        } catch (const std::exception&) {
        }
        console.PrintError("Введите корректное положительное число.");
    }
}

bool IsPhoneConfigured() {
    if (my_phone.has_value()) {
        return true;
    }

    console.PrintError("Сначала настройте телефон (пункт 4).");
    return false;
}

str ToLower(str value) {
    std::transform(value.begin(), value.end(), value.begin(),
        [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return value;
}

void ConfigurePhone() {
    if (my_phone) {
        console.PrintError("Телефон уже настроен.");
        return;
    }

    const str number = ReadNonEmpty("Ваш номер телефона: ");
    const double initial_balance = ReadPositiveDouble("Начальный баланс: ");

    auto created = Phone::Create(number);
    if (!created) {
        console.PrintError("Не удалось создать телефон.");
        return;
    }

    my_phone.emplace(std::move(*created));
    my_phone->to_up_balance(initial_balance);

    try {
        mq_client->StartConsumeRoutine(number, onMessage, onError, onSuccess);
        console.PrintText("Телефон настроен. Номер: " + number);
    } catch (...) {
        my_phone.reset();
        throw;
    }
}

void WaitForIncomingCall() {
    if (!IsPhoneConfigured()) {
        return;
    }

    console.PrintText(
        "Ожидание входящего вызова. Нажмите Enter, чтобы проверить состояние, "
        "или введите q для возврата в меню."
    );

    while (my_phone->GetStateType() != PhoneState::RINGING) {
        const str input = console.Read("Ожидание: ");
        if (ToLower(input) == "q") {
            return;
        }

        if (my_phone->GetStateType() == PhoneState::CALLING ||
            my_phone->GetStateType() == PhoneState::TALKING) {
            console.PrintError("Телефон уже занят другим вызовом.");
            return;
        }

        if (my_phone->GetStateType() == PhoneState::BLOCKED) {
            console.PrintError("Телефон заблокирован из-за нулевого баланса.");
            return;
        }
    }

    const str peer = my_phone->GetFirstNumberFromIncomingQueue();
    str answer;

    do {
        answer = ToLower(console.Read(
            "Входящий вызов от " + peer + ". Принять? (y/n): "
        ));
    } while (answer != "y" && answer != "n");

    if (answer == "y") {
        my_phone->accept_call(peer);
    } else {
        my_phone->finish_call(peer);
    }
}

void PrintPhoneConfiguration() {
    if (!IsPhoneConfigured()) {
        return;
    }

    const json status{
        {"phone_number", my_phone->GetPhoneNumber()},
        {"balance", my_phone->GetBalance()},
        {"state", my_phone->GetStateName()},
        {"peer", my_phone->GetPeerNumber()}
    };

    console.PrintText(status.dump(4));
}

void OpenChat() {
    if (!IsPhoneConfigured()) {
        return;
    }

    if (my_phone->GetStateType() != PhoneState::TALKING) {
        console.PrintError("Чат доступен только во время активного разговора.");
        return;
    }

    const str peer = my_phone->GetPeerNumber();
    console.PrintText(
        "Чат с " + peer +
        ". Команды: /exit - вернуться в меню, /hangup - завершить разговор."
    );

    const UUID subscription_id = my_phone->SubscribeListeningMessage(
        [](Message& message) {
            if (message.point == Person::ME) {
                console.PrintText("[Вы]: " + message.text);
            } else {
                const str peer_number = my_phone ? my_phone->GetPeerNumber() : str{};
                console.PrintText("[" + peer_number + "]: " + message.text);
            }
        }
    );

    struct SubscriptionGuard {
        Phone* phone;
        UUID id;
        ~SubscriptionGuard() {
            if (phone) {
                phone->UnSubscribeListeningMessage(id);
            }
        }
    } guard{&*my_phone, subscription_id};

    my_phone->PrintHistoryMessage();

    while (my_phone && my_phone->GetStateType() == PhoneState::TALKING) {
        const str message = console.Read("Вы: ");

        if (message == "/exit") {
            break;
        }

        if (message == "/hangup") {
            my_phone->finish_call(my_phone->GetPeerNumber());
            break;
        }

        if (!message.empty()) {
            my_phone->send_message(message);
        }
    }
}

void Shutdown(std::thread& event_loop_thread) {
    mq_client.reset();
    loop.stop();

    if (event_loop_thread.joinable()) {
        event_loop_thread.join();
    }
}

} 

static str ToString(ACTIONS action) {
    switch (action) {
        case ACTIONS::TO_CALL: return "Позвонить";
        case ACTIONS::TO_WAIT_INCOMING_EVENT: return "Ожидать входящие вызовы";
        case ACTIONS::TOP_UP_BALANCE: return "Пополнить баланс";
        case ACTIONS::CONFIGURE_DEVICE: return "Настроить телефон";
        case ACTIONS::PRINT_CONFIGURATION: return "Показать конфигурацию телефона (JSON)";
        case ACTIONS::OPEN_CHAT_WITH_PEER: return "Открыть чат с пиром";
        case ACTIONS::FINISH_A_CALL: return "Завершить звонок с пиром";
        case ACTIONS::EXIT: return "Выход";
    }
    return "Неизвестное действие";
}

void Application::run() {
    std::thread event_loop_thread;

    try {
        event_loop_thread = loop.run_loop();
        mq_client = std::make_unique<RabbitMQClient>(RABBITMQ_URI, &loop);

        PrintHelloMessage();

        bool running = true;
        while (running) {
            PrintAvailableActions();

            try {
                const ACTIONS choice = _choose_action();
                if (choice == ACTIONS::EXIT) {
                    running = false;
                } else {
                    _handle_choice(choice);
                }
            } catch (const std::exception& error) {
                console.PrintError(error.what());
            }
        }

        Shutdown(event_loop_thread);
    } catch (const std::exception& error) {
        console.PrintError(str("Критическая ошибка приложения: ") + error.what());
        Shutdown(event_loop_thread);
    }
}

void Application::PrintHelloMessage() {
    console.ToForeground(ConsoleColor::RED).PrintText(ascii_art);
}

void Application::PrintAvailableActions() {
    for (int i = 0; i <= static_cast<int>(ACTIONS::EXIT); ++i) {
        const auto action = static_cast<ACTIONS>(i);
        console.ToForeground(ConsoleColor::YELLOW)
            .PrintText(std::to_string(i + 1) + ". ", true);
        console.ToForeground(ConsoleColor::GREEN)
            .PrintText(ToString(action));
    }
}

ACTIONS Application::_choose_action() {
    while (true) {
        const str input = console.ToForeground(ConsoleColor::WHITE)
                              .Read("Выберите действие ");
        try {
            std::size_t parsed = 0;
            const int choice = std::stoi(input, &parsed);

            if (parsed == input.size() &&
                choice >= 1 &&
                choice <= static_cast<int>(ACTIONS::EXIT) + 1) {
                return static_cast<ACTIONS>(choice - 1);
            }
        } catch (const std::exception&) {
            // Invalid input is reported below.
        }

        console.PrintError("Введите номер действия от 1 до 8.");
    }
}

void Application::_handle_choice(ACTIONS choice) {
    switch (choice) {
        case ACTIONS::TO_CALL:
            if (IsPhoneConfigured()) {
                my_phone->call(ReadNonEmpty("Номер абонента: "));
            }
            break;

        case ACTIONS::TO_WAIT_INCOMING_EVENT:
            WaitForIncomingCall();
            break;

        case ACTIONS::TOP_UP_BALANCE:
            if (IsPhoneConfigured()) {
                my_phone->to_up_balance(ReadPositiveDouble("Сумма пополнения: "));
                console.PrintText("Баланс успешно пополнен.");
            }
            break;

        case ACTIONS::CONFIGURE_DEVICE:
            ConfigurePhone();
            break;

        case ACTIONS::PRINT_CONFIGURATION:
            PrintPhoneConfiguration();
            break;

        case ACTIONS::OPEN_CHAT_WITH_PEER:
            OpenChat();
            break;

        case ACTIONS::FINISH_A_CALL:
            if (IsPhoneConfigured()) {
                my_phone->finish_call(my_phone->GetPeerNumber());
            }
            break;

        case ACTIONS::EXIT:
            exit(0);
            break;
    }
}
