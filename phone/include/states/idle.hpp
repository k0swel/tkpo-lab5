#ifndef H_IDLE_A_CALL
#define H_IDLE_A_CALL
#include "../state_interface.hpp"
class IdleState : public PhoneStateI {
public:
    IdleState();
    void call(Phone* context, str phone_number) noexcept(false) override;
    void accept_call(Phone* context) override;
    void finish_call(Phone* context) override;
    void to_up_balance(Phone* context, double rubbles) override;

private:

};
#endif