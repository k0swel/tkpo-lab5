#ifndef H_STATE_ERRORS
#define H_STATE_ERRORS
#include <stdexcept>
#include "../../beautiful_console/console.hpp"

extern Console console;


namespace StateErrors {
    class NegativeBalanceError: public std::logic_error {
    public:
        NegativeBalanceError(const char* text): std::logic_error(text) {};
    };
    class InsuitableStateError: public std::logic_error { 
    public:
        InsuitableStateError(const char* text) : std::logic_error(text) {};
    };
    class CompanionIgnoredACall: public std::logic_error {
    public:
        CompanionIgnoredACall(const char* text): std::logic_error(text) {};
    };
    class CompanionRejectedACall: public std::logic_error {
    public:
        CompanionRejectedACall(const char* text): std::logic_error(text) {};
    };
};

namespace PhoneRepositoryErrors {
    class PhoneDoesNotExistsError: public std::logic_error {
    public:
        PhoneDoesNotExistsError(const char* text) : std::logic_error(text) {};    
    };
};

#endif