#ifndef H_BLOCKED_STATE
#define H_BLOCKED_STATE
#include "../state_interface.hpp"
class BlockedState final : public PhoneStateI {
public:
    BlockedState();
    void call(Phone*, str) override;
    void accept_call(Phone*, str) override;
    void finish_call(Phone*, str) override;
    void send_message(Phone*, str) override;
    void to_up_balance(Phone*, double) override;
};
#endif
