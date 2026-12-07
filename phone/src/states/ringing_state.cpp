#include "../../include/states/ringing_state.hpp"
#include "../../include/states/talking_state.hpp"
#include "../../include/states/idle.hpp"
#include "../../include/errors.hpp"
RingingState::RingingState(): PhoneStateI(PhoneState::RINGING) {};
void RingingState::call(Phone* context, str phone_number) {
    #define BYTE 1
    char error_buffer[512 * BYTE];
    #undef BYTE
    sprintf_s(error_buffer, "A phone (%s) is in the Ringing. Outgoing calling is not possible", context->GetUUID().c_str());
    throw StateErrors::InsuitableStateError(error_buffer);
}


void RingingState::accept_call(Phone* context)  {
    context->change_state(TalkingState());
    // здесь amqp создат очередь с Auto-Delete флагом
}

void RingingState::finish_call(Phone* context) {
    context->change_state(IdleState());
}

void RingingState::to_up_balance(Phone* context, double rubbles) {
    #define BYTE 1
    char error_buffer[512 * BYTE];
    #undef BYTE
    sprintf_s(error_buffer, "A phone (%s) is in the RingingState. To up a Balance is not possible", context->GetPhoneNumber().c_str());
    throw StateErrors::InsuitableStateError(error_buffer);
}