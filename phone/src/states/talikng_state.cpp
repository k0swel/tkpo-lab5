#include "../../include/states/talking_state.hpp"
#include "../../include/phone.hpp"
#include "../../include/states/idle.hpp"
#include "../../include/errors.hpp"
#include "../../../beautiful_console/console.hpp"
extern Console console;

TalkingState::TalkingState() : PhoneStateI(PhoneState::TALKING) {}
void TalkingState::call(Phone*, str) { throw StateErrors::InsuitableStateError("Нельзя начать второй вызов во время разговора"); }
void TalkingState::accept_call(Phone*, str) { throw StateErrors::InsuitableStateError("Нельзя принять второй вызов во время разговора"); }
void TalkingState::finish_call(Phone* phone, str peer) {
    if (peer.empty()) peer = phone->GetPeerNumber();
    if (peer.empty()) throw StateErrors::InsuitableStateError("Нет активного собеседника");
    phone->_sendProtocolEvent("CALL_ENDED", peer, "");
    phone->ClearPeerNumber();
    phone->change_state(std::make_unique<IdleState>());
    console.PrintText("Разговор завершён.");
}
void TalkingState::send_message(Phone* phone, str text) {
    if (text.empty()) return;
    const str peer = phone->GetPeerNumber();
    if (peer.empty()) throw StateErrors::InsuitableStateError("Нет активного собеседника");
    if (!phone->_sendProtocolEvent("CHAT_MESSAGE", peer, text))
        throw std::runtime_error("Не удалось отправить сообщение");
    phone->_history_of_chat.push_back(Message{.point = Person::ME, .text = text});
}
void TalkingState::to_up_balance(Phone*, double) { throw StateErrors::InsuitableStateError("Нельзя пополнить баланс во время разговора"); }
