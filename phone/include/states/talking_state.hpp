#ifndef H_TALKING_STATE
#define H_TALKING_STATE
#include "../state_interface.hpp"
class TalkingState final : public PhoneStateI {
public:
    TalkingState();
    void call(Phone*, str) override;
    void accept_call(Phone*, str) override;
    void finish_call(Phone*, str) override;
    void send_message(Phone*, str) override;
    void to_up_balance(Phone*, double) override;
};
#endif
