#ifndef H_TALKING_STATE
#define H_TALKING_STATE
#include "../state_interface.hpp"

class TalkingState: public PhoneStateI {
public:
    TalkingState();
    void call (Phone* context, str phone_number) override;
    void accept_call(Phone* context) override;
    void finish_call(Phone* context) override;
    void to_up_balance(Phone* context, double rubbles) override;
};

#endif