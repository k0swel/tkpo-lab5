#include "../../include/states/blocked_state.hpp"
#include "../../include/phone.hpp"
#include "../../include/states/idle.hpp"
#include "../../include/errors.hpp"
#include "../../../beautiful_console/console.hpp"
extern Console console;

BlockedState::BlockedState() : PhoneStateI(PhoneState::BLOCKED) {}
void BlockedState::call(Phone*, str) { throw StateErrors::InsuitableStateError("Телефон заблокирован: недостаточно средств"); }
void BlockedState::accept_call(Phone*, str) { throw StateErrors::InsuitableStateError("Телефон заблокирован"); }
void BlockedState::finish_call(Phone*, str) { throw StateErrors::InsuitableStateError("Нет активного вызова"); }
void BlockedState::send_message(Phone*, str) { throw StateErrors::InsuitableStateError("Телефон заблокирован"); }
void BlockedState::to_up_balance(Phone* phone, double amount) {
    if (amount <= 0.0) throw StateErrors::NegativeBalanceError("Сумма должна быть положительной");
    phone->to_up_balance(amount);
    console.PrintText("Баланс пополнен на " + std::to_string(amount) + " рублей");
    if (phone->GetBalance() > 0.0) phone->change_state(std::make_unique<IdleState>());
}
