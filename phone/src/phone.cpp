#include "../include/phone.hpp"
#include <chrono>
#include <cstdint>
#include <utility>
#include <nlohmann/json.hpp>
#include "../../beautiful_console/console.hpp"
#include "../include/errors.hpp"
extern Console console;
extern std::unique_ptr<RabbitMQClient> mq_client;

namespace {
using json = nlohmann::json;
std::uint64_t unix_timestamp() {
    return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now().time_since_epoch()).count());
}
}

void Phone::_printMessage(Message& msg) {
    switch (msg.point) {
    case Person::ABONENT: {
        str peer = GetPeerNumber();
        console.PrintText("\r[" + peer + "]: " + msg.text);
        break;
    }
    case Person::ME: {
        console.PrintText("\r[ME]: " + msg.text);
        break;
    }
}
}

Phone::Phone(const str& number, std::unique_ptr<PhoneStateI> initial)
    : phone_number_(number), state_(std::move(initial)) {}
Phone::~Phone() = default;

std::optional<Phone> Phone::Create(const std::string& number) {
    if (number.empty()) throw std::invalid_argument("Номер телефона не может быть пустым");
    if (PhoneNumberExists(number))
        throw StateErrors::PhoneAlreadyExists("Номер " + number + " уже зарегистрирован");
    Phone phone(number, std::make_unique<IdleState>());
    if (!phone.RegisterToGlobalNetwork())
        throw StateErrors::PhoneAlreadyExists("Не удалось зарегистрировать номер " + number);
    console.PrintText("Номер телефона " + number + " успешно добавлен в сеть");
    return std::optional<Phone>(std::move(phone));
}

bool Phone::RegisterToGlobalNetwork() {
    if (!mq_client) throw std::runtime_error("RabbitMQ client не инициализирован");
    try {
        mq_client->DeclareQueue(phone_number_, AMQP::autodelete | AMQP::durable);
        return true;
    } catch (const RabbitMQErrors::QueueAlreadyExists&) {
        return false;
    }
}

void Phone::call(str peer) { std::lock_guard lock(*mutex_); state_->call(this, std::move(peer)); }
void Phone::accept_call(str peer) { std::lock_guard lock(*mutex_); state_->accept_call(this, std::move(peer)); }
void Phone::finish_call(str peer) { std::lock_guard lock(*mutex_); state_->finish_call(this, std::move(peer)); }
void Phone::send_message(str text) { std::lock_guard lock(*mutex_); state_->send_message(this, std::move(text)); }
void Phone::to_up_balance(double amount) { std::lock_guard lock(*mutex_); balance += amount; }

void Phone::change_state(std::unique_ptr<PhoneStateI> next) {
    std::lock_guard lock(*mutex_);
    if (!next) throw std::invalid_argument("Новое состояние телефона не задано");
    state_ = std::move(next);
}

double Phone::GetBalance() const { std::lock_guard lock(*mutex_); return balance; }
str Phone::GetPhoneNumber() const { std::lock_guard lock(*mutex_); return phone_number_; }
double Phone::GetProbabilityOfReceivingACall() const { std::lock_guard lock(*mutex_); return probability_of_receiving_a_call; }
PhoneState Phone::GetStateType() const { std::lock_guard lock(*mutex_); return state_->GetType(); }
str Phone::GetStateName() const { std::lock_guard lock(*mutex_); return state_->ToString(); }
UUID Phone::GetUUID() const { std::lock_guard lock(*mutex_); return id_; }

bool Phone::PhoneNumberExists(str number) {
    return mq_client && mq_client->pingQueueSync(std::move(number));
}

void Phone::SetPeerNumber(str peer) {
    this->_peer = peer;
}

str Phone::GetPeerNumber() const {
    return this->_peer;
}
void Phone::ClearPeerNumber() {
    this->_peer = "";
}

bool Phone::_sendProtocolEvent(const str& event, const str& recipient, const str& text) {
    std::lock_guard lock(*mutex_);
    if (!mq_client) throw std::runtime_error("RabbitMQ client не инициализирован");
    json packet{{"event", event}, {"from", phone_number_}, {"timestamp", unix_timestamp()}};
    if (!text.empty()) packet["text"] = text;
    return mq_client->sendMessageToQueueSync(packet.dump(), recipient);
}

void Phone::_sendErrorMessage(str text, str recipient) {
    std::lock_guard lock(*mutex_);
    _sendProtocolEvent("ERROR_MESSAGE", recipient, text);
}

void Phone::PrintHistoryMessage() {
    for(auto message: this->_history_of_chat) {
        _printMessage(message);
    }
}

void Phone::ClearHistoryMessage() {
    this->_history_of_chat.clear();
}

phoneNumber Phone::GetFirstNumberFromIncomingQueue() {
    return this->_incoming_queue.front();
}

void Phone::PopFirstNumberFromIncomingQueue() {
    this->_incoming_queue.pop();
}

// эту функцию вызывает строго клиент кролика
void Phone::HandleIncomingCall(const str& from) {
    std::lock_guard lock(*mutex_);
    if (state_->GetType() == PhoneState::IDLE && balance > 0.0) {
        phoneNumber peer_number_ = from;
        state_ = std::make_unique<RingingState>();
        console.PrintText("Входящий вызов от " + from + ". Выберите действие 2, чтобы принять или отклонить.");
        this->change_state(std::make_unique<RingingState>()); // меняем состояние в случае если приходит запрос из кролика
        this->_incoming_queue.push(peer_number_);
    } else {
        _sendProtocolEvent("CALL_REJECTED", from,
            balance <= 0.0 ? "Недостаточно средств" : "Абонент занят");
        }
    }
static std::list< std::pair<UUID, std::function<void(Message&)>> > _subscribers_function_on_incoming_messages;
    void Phone::HandleCallAccepted(const str& from) {
    std::lock_guard lock(*mutex_);
    if (state_->GetType() != PhoneState::CALLING) return;
    if (from != this->GetPeerNumber()) return;
    state_ = std::make_unique<TalkingState>();
    console.PrintText("Абонент " + from + " принял вызов. Разговор начат.");
}
void Phone::HandleCallRejected(const str& from, const str& reason) {
    std::lock_guard lock(*mutex_);
    if (state_->GetType() != PhoneState::CALLING || this->GetPeerNumber() != from) return;
    console.PrintText("Вызов отклонён абонентом " + from +
        (reason.empty() ? std::string{} : ". Причина: " + reason));
    this->ClearPeerNumber();
    state_ = std::make_unique<IdleState>();
}
void Phone::HandleIncomingMessage(const str& from, const str& text) {
    std::lock_guard lock(*mutex_);
    if (state_->GetType() != PhoneState::TALKING || this->GetPeerNumber() != from) {
        console.PrintError("Сообщение от " + from + " получено вне активного разговора");
        return;
    }
    Message msg{.point = Person::ABONENT, .text = text};
    this->_history_of_chat.push_back(msg);
    for (auto func: _subscribers_function_on_incoming_messages) {
        func.second(msg);
    }
}
void Phone::HandleRemoteHangup(const str& from) {
    std::lock_guard lock(*mutex_);
    if (this->GetPeerNumber() != from) return;
    console.PrintText("Абонент " + from + " завершил разговор.");
    this->ClearPeerNumber();
    this->ClearHistoryMessage();
    state_ = std::make_unique<IdleState>();
}
void Phone::HandleRemoteCancel(const str& from) {
    std::lock_guard lock(*mutex_);
    if (this->GetPeerNumber() != from) return;
    if (state_->GetType() != PhoneState::RINGING && state_->GetType() != PhoneState::TALKING) return;
    console.PrintText("Абонент " + from + " отменил вызов.");
    this->ClearPeerNumber();
    state_ = std::make_unique<IdleState>();
}


#include "../../utils/uuid.h"

UUID Phone::SubscribeListeningMessage(std::function<void(Message&)> callback_fn) {
    std::string uuid = GenerateUUID();
    std::pair<std::string, std::function<void(Message&)>> pair(uuid, callback_fn);
    _subscribers_function_on_incoming_messages.push_back(pair);
    return uuid;
}

void Phone::UnSubscribeListeningMessage(UUID subscribe_id) {
    _subscribers_function_on_incoming_messages.remove_if(
        [subscribe_id](const auto& subscriber) {
            return subscriber.first == subscribe_id;
        }
    );
}