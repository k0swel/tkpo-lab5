#include "../../include/states/ringing_state.hpp"
#include "../../include/phone.hpp"
#include "../../include/states/idle.hpp"
#include "../../include/states/talking_state.hpp"
#include "../../include/errors.hpp"
#include "../../../beautiful_console/console.hpp"
extern Console console;

RingingState::RingingState() : PhoneStateI(PhoneState::RINGING) {}
void RingingState::call(Phone*, str) { throw StateErrors::InsuitableStateError("Есть входящий вызов"); }
void RingingState::accept_call(Phone* phone, str peer) {

    if (!phone->_sendProtocolEvent("CALL_ACCEPTED", peer)) {
        phone->_sendProtocolEvent("CALL_REJECTED", peer, "Не удалось принять вызов");
        phone->ClearPeerNumber();
        phone->ClearHistoryMessage();
        phone->change_state(std::make_unique<IdleState>());
        throw std::runtime_error("Не удалось подтвердить вызов");
    }
    if (peer != phone->_incoming_queue.front()) { return;}
    phone->change_state(std::make_unique<TalkingState>());
    phone->SetPeerNumber(peer);
    phone->PopFirstNumberFromIncomingQueue();
    console.PrintText("Вы приняли вызов от " + peer);
}
void RingingState::finish_call(Phone* phone, str peer) {
    phone->_sendProtocolEvent("CALL_REJECTED", peer, "Вызов отклонён");
    phone->ClearPeerNumber();
    phone->change_state(std::make_unique<IdleState>());
    console.PrintText("Входящий вызов отклонён.");
}
void RingingState::send_message(Phone*, str) { throw StateErrors::InsuitableStateError("Сначала примите вызов"); }
void RingingState::to_up_balance(Phone*, double) { throw StateErrors::InsuitableStateError("Нельзя пополнить баланс во время входящего вызова"); }
