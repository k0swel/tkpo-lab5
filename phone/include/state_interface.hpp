#ifndef H_STATE_INTERFACE
#define H_STATE_INTERFACE
#include <string>
#include <concepts>
#include <stdexcept>
#include <cstring>
#include "./phone.hpp"
using str = std::string;

enum class PhoneState {
    IDLE,
    RINGING,
    TALKING,
    BLOCKED,
};


// состояние телефонного аппарата (интерфейс)
class PhoneStateI {
public:
    explicit PhoneStateI(PhoneState literal): state_literal(literal) {};
    virtual void call(Phone* context, str phone_number);
    virtual void accept_call(Phone* context) ;
    virtual void finish_call(Phone* context);
    virtual void to_up_balance(Phone* context, double rubbles);
    PhoneStateI() = default;
    virtual ~PhoneStateI();
    const PhoneState state_literal;

protected:
    template<typename ERROR>
    requires std::derived_from<ERROR, std::exception>
    static void push_error(const char* text) {
        ERROR err(text);
        throw err;
    }
};

#endif