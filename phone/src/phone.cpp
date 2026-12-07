#include "./include/phone.hpp"

Phone::Phone(str phone_number, int balance, double probability_of_receiving_a_call, PhoneStateI state): phone_number(phone_number), balance(balance), probability_of_receiving_a_call(probability_of_receiving_a_call), state(state) {

}

Phone::~Phone() {
}

void Phone::call(str phone_number) {
    state.call(this, phone_number);
}

void Phone::accept_call() {
    state.accept_call(this);
}

void Phone::finish_call() {
    state.finish_call(this);
}

void Phone::to_up_balance(double rubbles) {
    state.to_up_balance(this, rubbles);
}

void Phone::change_state(PhoneStateI state) {
    this->state = state;
}

double Phone::GetBalance() {
    return this->balance;
}

str Phone::GetPhoneNumber() {
    return this->phone_number;
}

double Phone::GetProbabilityOfReceivingACall() {
    return this->probability_of_receiving_a_call;
}

PhoneStateI Phone::GetState() {
    return this->state;
}

UUID Phone::GetUUID() {
    return this->id;
}

void Phone::SetIncomingCallInfo(str phone_number) {
    this->incoming_call_character.caller_number = phone_number;
    this->incoming_call_character.is_cleared = false;
}

void Phone::ClearIncomingCallInfo() {
    this->incoming_call_character.is_cleared = true;
    this->incoming_call_character.caller_number = "";
}