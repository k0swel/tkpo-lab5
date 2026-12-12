#ifndef H_RABBITMQ_ERRORS
#define H_RABBITMQ_ERRORS
#include <stdexcept>

namespace RabbitMQErrors {
    class QueueDoesNotExists: public std::logic_error {
    public:
        QueueDoesNotExists(const std::string& text): std::logic_error(text) {};
    };
    class QueueAlreadyExists: public std::logic_error {
    public:
        QueueAlreadyExists(const std::string& text): std::logic_error(text) {};
    };
    class EchangeDoesNotExists: public std::logic_error {
    public:
        EchangeDoesNotExists(const std::string& text): std::logic_error(text) {};
    };
    class ImpossibleBindQueue: public std::logic_error {
    public:
        ImpossibleBindQueue(const std::string& text): std::logic_error(text) {};
    };
    class DeprecatedFeature: public std::logic_error {
    public:
        DeprecatedFeature(const std::string& text): std::logic_error(text) {};
    };
};

#endif
