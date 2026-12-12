#ifndef H_PHONE
#define H_PHONE
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include "./state_interface.hpp"
#include "../include/states/blocked_state.hpp"
#include "../include/states/calling_state.hpp"
#include "../include/states/ringing_state.hpp"
#include "../include/states/talking_state.hpp"
#include "../include/states/idle.hpp"
#include "../../rabbitmq/include/rabbitmq.hpp"
#include <queue>
#include <list>
using str = std::string;
using UUID = std::string;

using phoneNumber = str;

enum class Person {
    ME,
    ABONENT,
};

struct Message {
    Person point;
    str text;
};

class Phone {
public:
    static std::optional<Phone> Create(const std::string&);
    Phone(const Phone&) = delete;
    Phone& operator=(const Phone&) = delete;
    Phone(Phone&&) noexcept = default;
    Phone& operator=(Phone&&) noexcept = default;
    ~Phone();

    void call(str);
    void accept_call(str);
    void finish_call(str);
    void send_message(str);
    void to_up_balance(double);
    void change_state(std::unique_ptr<PhoneStateI>);
    bool RegisterToGlobalNetwork();

    double GetBalance() const;
    str GetPhoneNumber() const;
    double GetProbabilityOfReceivingACall() const;
    PhoneState GetStateType() const;
    str GetStateName() const;
    str GetPeerNumber() const; // получает номер телефона пира
    void SetPeerNumber(str peer);
    UUID GetUUID() const;
    static bool PhoneNumberExists(str);
    phoneNumber GetFirstNumberFromIncomingQueue();
    void PopFirstNumberFromIncomingQueue();
    void ClearPeerNumber(); // удаляет из очереди входящих вызовов последнего абонента и ничего.

    // Обработчики событий кролика
    void HandleIncomingCall(const str&);
    void HandleCallAccepted(const str&);
    void HandleCallRejected(const str&, const str& reason = {});
    void HandleIncomingMessage(const str&, const str&);
    void HandleRemoteHangup(const str&);
    void HandleRemoteCancel(const str&);

    void ClearHistoryMessage();
    void PrintHistoryMessage();
    UUID SubscribeListeningMessage(std::function<void(Message&)> callback_fn);
    void UnSubscribeListeningMessage(UUID subscribe_id);
    friend class RingingState;
    friend class CallingState;
    friend class IdleState;
    friend class TalkingState;
    friend int main();
    private:
    std::queue<phoneNumber> _incoming_queue;
    Phone(const str&, std::unique_ptr<PhoneStateI>);
    // отправить сообщение абоненту через кролика
    bool _sendProtocolEvent(const str& event, const str& recipient, const str& text = {});
    // отправить абоненту сообщение об ошибке через кролика
    void _sendErrorMessage(str, str);
    void _printMessage(Message& msg);
    mutable std::shared_ptr<std::recursive_mutex> mutex_{std::make_shared<std::recursive_mutex>()};
    double balance{0.0};
    str phone_number_;
    double probability_of_receiving_a_call{0.0};
    std::unique_ptr<PhoneStateI> state_;
    std::list<Message> _history_of_chat;
    UUID id_;
    str _peer;
};
#endif
