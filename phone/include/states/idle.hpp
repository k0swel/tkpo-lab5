#ifndef H_IDLE_A_CALL
#define H_IDLE_A_CALL
#include "../state_interface.hpp"
class IdleState final : public PhoneStateI {
public:
    IdleState();
    void call(Phone*, str) override;
    void accept_call(Phone*, str) override;
    void finish_call(Phone*, str) override;
    void send_message(Phone*, str) override;
    void to_up_balance(Phone*, double) override;
};
#endif
