#include "../../include/states/idle.hpp"
#include "../../include/phone.hpp"
#include "../../include/states/blocked_state.hpp"
#include "../../include/states/calling_state.hpp"
#include "../../include/errors.hpp"
#include "../../../beautiful_console/console.hpp"
extern Console console;

IdleState::IdleState() : PhoneStateI(PhoneState::IDLE) {}
void IdleState::call(Phone* phone, str peer) {
    if (peer.empty()) throw std::invalid_argument("Номер абонента не задан");
    if (phone->GetBalance() <= 0.0) {
        phone->change_state(std::make_unique<BlockedState>());
        throw StateErrors::NegativeBalanceError("Недостаточно средств для звонка");
    }
    if (!Phone::PhoneNumberExists(peer)) {
        console.PrintError("Номер телефона " + peer + " не существует");
        return;
    }
    phone->SetPeerNumber(peer);
    if (!phone->_sendProtocolEvent("INCOMING_CALL", peer, "")) {
        phone->ClearPeerNumber();
        throw std::runtime_error("Не удалось отправить запрос на вызов");
    }
    phone->change_state(std::make_unique<CallingState>());
    console.PrintText("Вызов абонента " + peer + " отправлен. Ожидаем ответа.");
}
void IdleState::accept_call(Phone*, str) { throw StateErrors::InsuitableStateError("Нет входящего вызова"); }
void IdleState::finish_call(Phone*, str) { throw StateErrors::InsuitableStateError("Нет активного вызова"); }
void IdleState::send_message(Phone*, str) { throw StateErrors::InsuitableStateError("Сначала установите соединение"); }
void IdleState::to_up_balance(Phone* phone, double amount) {
    if (amount <= 0.0) throw StateErrors::NegativeBalanceError("Сумма должна быть положительной");
    phone->to_up_balance(amount);
    console.PrintText("Баланс пополнен на " + std::to_string(amount) + " рублей");
}
