#ifndef H_STATE_INTERFACE
#define H_STATE_INTERFACE
#include <concepts>
#include <exception>
#include <string>
using str = std::string;
class Phone;
enum class PhoneState { IDLE, CALLING, RINGING, TALKING, BLOCKED };

// Паттерн «Состояние»: Phone делегирует операции текущему объекту состояния.
class PhoneStateI {
public:
    explicit PhoneStateI(PhoneState state) : state_literal(state) {}
    virtual ~PhoneStateI() = default;
    virtual void call(Phone*, str) = 0;
    virtual void accept_call(Phone*, str) = 0;
    virtual void finish_call(Phone*, str) = 0;
    virtual void send_message(Phone*, str) = 0;
    virtual void to_up_balance(Phone*, double) = 0;
    PhoneState GetType() const noexcept { return state_literal; }
    std::string ToString() const {
        switch (state_literal) {
            case PhoneState::IDLE: return "Idle";
            case PhoneState::CALLING: return "Calling";
            case PhoneState::RINGING: return "Ringing";
            case PhoneState::TALKING: return "Talking";
            case PhoneState::BLOCKED: return "Blocked";
        }
        return "Undefined";
    }
protected:
    template<class Error> requires std::derived_from<Error, std::exception>
    static void push_error(const char* message) { throw Error(message); }
    PhoneState state_literal;
};
#endif
