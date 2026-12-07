#ifndef H_PHONE
#define H_PHONE

#include <string>
#include "./state_interface.hpp"
#include "../include/states/blocked_state.hpp"
#include "../include/states/ringing_state.hpp"
#include "../include/states/talking_state.hpp"

#include <utility>
using str = std::string;
using UUID = std::string;

struct IncomingCall {
    str caller_number;
    bool is_cleared = false;
};

class Phone {
public:
    Phone(str phone_number, int balance, double probability_of_receiving_a_call, PhoneStateI state);
    bool call(str phone_number); // make a redirect to state->call();
    void accept_call(); // make a redirect to state->accept_call();
    void finish_call(); // make a redirect to state->finish_call();
    void to_up_balance(double rubbles); // make a redirect to state->to_up_balance();
    void change_state(PhoneStateI state);


    // get/set
    double GetBalance();
    str GetPhoneNumber();
    double GetProbabilityOfReceivingACall();
    PhoneStateI GetState();
    UUID GetUUID();
    IncomingCall* GetIncomingCallInfo();
    void SetIncomingCallInfo(str phone_number);
    void ClearIncomingCallInfo();
    friend class IdleState;
    friend class BlockedState;
    friend class RingingState;
    friend class TalkingState;
private:
    double balance;
    str phone_number;
    double probability_of_receiving_a_call;
    PhoneStateI state;
    UUID id;
    IncomingCall incoming_call_character;
};

#endif