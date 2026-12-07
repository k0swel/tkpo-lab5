#include "../../include/states/blocked_state.hpp"
#include "../../include/errors.hpp"

BlockedState::BlockedState(): PhoneStateI(PhoneState::BLOCKED) {}

void BlockedState::call(Phone* context, str phone_number) {
    new StateErrors::InsuitableStateError("A Phone is in blocked state. A call is not possible");
}

void BlockedState::accept_call(Phone* context) {
    new StateErrors::InsuitableStateError("A Phone is in blocked state. An accept_call is not possible");
}

void BlockedState::finish_call(Phone* context) {
    // todo
}

void BlockedState::to_up_balance(Phone* context, double rubbles) {
    context->balance = context->GetBalance() + rubbles;
}