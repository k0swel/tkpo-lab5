#ifndef H_RINGING_STATE
#define H_RINGING_STATE
#include "../state_interface.hpp"
class RingingState final : public PhoneStateI {
public:
    RingingState();
    void call(Phone*, str) override;
    void accept_call(Phone*, str) override;
    void finish_call(Phone*, str) override;
    void send_message(Phone*, str) override;
    void to_up_balance(Phone*, double) override;
};
#endif
