#ifndef H_CALLING_STATE
#define H_CALLING_STATE
#include "../state_interface.hpp"
class CallingState final : public PhoneStateI {
public:
    CallingState();
    void call(Phone*, str) override;
    void accept_call(Phone*, str) override;
    void finish_call(Phone*, str) override;
    void send_message(Phone*, str) override;
    void to_up_balance(Phone*, double) override;
};
#endif
