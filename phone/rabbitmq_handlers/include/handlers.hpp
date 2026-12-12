#ifndef H_RABBITMQ_HANDLERS_PHONE
#define H_RABBITMQ_HANDLERS_PHONE
#include <amqpcpp.h>
#include <memory>
#include <nlohmann/json.hpp>
#include <string>
#include "../../include/phone.hpp"
#include "../../../beautiful_console/console.hpp"
#include "../../../rabbitmq/include/rabbitmq.hpp"

extern std::unique_ptr<RabbitMQClient> mq_client;
extern std::optional<Phone> my_phone;
extern Console console;

inline void onMessage(const AMQP::Message& msg, uint64_t, bool) {
    try {
        #define NULL_SYMBOL 1
        const auto packet = nlohmann::json::parse(std::string(msg.body(), msg.bodySize()));
        #undef NULL_SYMBOL
        #ifdef DEBUG
            console.PrintDebug("Пришло сообщение от кролика: " + packet.dump());
        #endif
        const std::string event = packet.value("event", packet.value("action", ""));
        const std::string from = packet.value("from", "");
        const std::string text = packet.value("text", packet.value("value", ""));
        if (!my_phone) {
            console.PrintError("Получено сообщение до настройки телефона");
            return;
        }

        if (event == "INCOMING_CALL") {
            my_phone->HandleIncomingCall(from);
        } else if (event == "CALL_ACCEPTED" ||
                   (event == "THE_VERDICT_ON_THE_CALL_PROPOSAL" && (text == "y" || text == "Y"))) {
            my_phone->HandleCallAccepted(from);
        } else if (event == "CALL_REJECTED" ||
                   (event == "THE_VERDICT_ON_THE_CALL_PROPOSAL" && (text == "n" || text == "N"))) {
            my_phone->HandleCallRejected(from, text);
        } else if (event == "CALL_CANCELLED") {
            my_phone->HandleRemoteCancel(from);
        } else if (event == "CHAT_MESSAGE" || event == "PACKET_DATA") {
            my_phone->HandleIncomingMessage(from, text);
        } else if (event == "CALL_ENDED") {
            my_phone->HandleRemoteHangup(from);
        } else if (event == "ERROR_MESSAGE") {
            console.PrintError("Сообщение об ошибке от " + from + ": " + text);
        } else if (!event.empty()) {
            console.PrintError("Неизвестное событие RabbitMQ: " + event);
        }
    } catch (const std::exception& error) {
        console.PrintError(std::string("Ошибка обработки входящего сообщения: ") + error.what());
    }
}

inline void onSuccess(const str& tag) { console.PrintDebug("Consumer " + tag + " успешно запущен!"); }
inline void onError(const char* err) { console.PrintError("Ошибка consumer: " + str(err ? err : "unknown")); }
#endif
