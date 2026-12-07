#include "../../include/states/idle.hpp"
#include "../../include/errors.hpp"
#include "../../include/states/blocked_state.hpp"
#include "../../include/states/talking_state.hpp"
#include "../../include/states/ringing_state.hpp"
#include "../../../beautiful_console/console.hpp"
#include "../../include/repository/phone_repository.hpp"
#include <map>
#include <thread>
#include <chrono>
extern PhoneRepository phone_database;
extern Console console;

IdleState::IdleState(): PhoneStateI(PhoneState::IDLE) {}

void IdleState::call(Phone* context, str phone_number) {
    if (context->GetBalance() <= 0) {
        context->change_state(BlockedState());
        throw StateErrors::NegativeBalanceError("Negative balance. A call to abonent is not possible");
    }
    try {
        Phone& companion = phone_database.FindAPhoneByNumber(phone_number);
        companion.change_state(RingingState());
        context->change_state(TalkingState());
        int i = 0;
        while (companion.GetState().state_literal != PhoneState::TALKING) {
            if (i == 5) {
                context->change_state(IdleState());
                companion.change_state(IdleState());
                throw StateErrors::CompanionIgnoredACall(("A companion with phone number " + companion.GetPhoneNumber() + " ignored a call").c_str());
            }
            ++i;
            std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        }
        if (companion.GetState().state_literal == PhoneState::IDLE) {
            throw StateErrors::CompanionRejectedACall(("A companion with phone number " + companion.GetPhoneNumber() + " rejected a call").c_str());
        }
        else if (companion.GetState().state_literal == PhoneState::TALKING) {
            
        }
    }
    catch (PhoneRepositoryErrors::PhoneDoesNotExistsError err) {
        console.ToForeground(ConsoleColor::RED).PrintText(err.what());
        #define BYTE 1
        char error_buffer[512 * BYTE];
        sprintf_s(error_buffer, "A phone number %s does not exists", phone_number.c_str());
        console.ToForeground(ConsoleColor::RED).PrintText(error_buffer);
        #undef BYTE
    }
}

void IdleState::accept_call(Phone* context) {
    #define BYTE 1
    char error_buffer[512 * BYTE];
    #undef BYTE
    sprintf_s(error_buffer, "A phone (%s) is in the IdleState. Accepting a call is not possible", context->GetUUID().c_str());
    throw StateErrors::InsuitableStateError(error_buffer);
}

void IdleState::finish_call(Phone* context) {
    #define BYTE 1
    char error_buffer[512 * BYTE];
    #undef BYTE
    sprintf_s(error_buffer, "A phone (%s) is in the IdleState. Finish a call is not possible", context->GetUUID().c_str());
    throw StateErrors::InsuitableStateError(error_buffer);
}

void IdleState::to_up_balance(Phone* context, double rubbles) {
    context->balance = context->GetBalance() + rubbles;
}