#include "../../include/states/talking_state.hpp"
#include "../../include/errors.hpp"

TalkingState::TalkingState(): PhoneStateI(PhoneState::TALKING) {};
void TalkingState::call(Phone* context, str phone_number) {
    throw StateErrors::InsuitableStateError("You are in the talking state. Another one calling is not possible");
}

void TalkingState::accept_call(Phone* context) {
    #define BYTE 1
    char error_buffer[512 * BYTE];
    #undef BYTE
    sprintf_s(error_buffer, "A phone (%s) is in the TalkingState. Accepting an another call is not possible", context->GetUUID().c_str());
    throw StateErrors::InsuitableStateError(error_buffer);
}

void TalkingState::finish_call(Phone* context) {
    #define BYTE 1
    char error_buffer[512 * BYTE];
    #undef BYTE
    sprintf_s(error_buffer, "A phone (%s) is in the TalkingState. Finish a call is not possible", context->GetUUID().c_str());
    throw StateErrors::InsuitableStateError(error_buffer);
}

void TalkingState::to_up_balance(Phone* context, double rubbles) {
        #define BYTE 1
    char error_buffer[512 * BYTE];
    #undef BYTE
    sprintf_s(error_buffer, "A phone (%s) is in the TalkingState. To up a Balance is not possible", context->GetPhoneNumber().c_str());
    throw StateErrors::InsuitableStateError(error_buffer);
}