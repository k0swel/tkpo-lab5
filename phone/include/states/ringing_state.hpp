#ifndef H_RINGING_STATE
#define H_RINGINS_STATE
#include "../state_interface.hpp"


class RingingState: public PhoneStateI {
public:
    RingingState();
    void call(Phone* context, str phone_number) override;
    void accept_call(Phone* context) override;
    void finish_call(Phone* context) override;
    void to_up_balance(Phone* context, double rubbles) override;

};
#endif