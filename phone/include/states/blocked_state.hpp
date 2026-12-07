#ifndef H_BLOCKED_STATE
#define H_BLOCKED_STATE
#include "../../include/state_interface.hpp"

class BlockedState: public PhoneStateI {
public:
    BlockedState();
    void call(Phone* context, str phone_number) override;
    void accept_call(Phone* context);
    void finish_call(Phone* context);
    void to_up_balance(Phone* context, double rubbles);

};

#endif