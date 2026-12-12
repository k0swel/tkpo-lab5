#ifndef H_RABBITMQ
#define H_RABBITMQ
#include <string>
#include <memory>
#include <utility>
#include <amqpcpp.h>
#include <amqpcpp/libev.h>    
#include "../include/errors.hpp"    
#include <stdexcept>
#include "ev.h"
#include <atomic>
#include "../../asyncio/include/asyncio.hpp"
#define RABBITMQ_SERVICE_QUEUE "k0swel_ping_queue"
#define AMPQ_DIRECT "amq.direct"
#define AMPQ_BIND_NAME(x) (x)


struct ResultOfAMPQOps {
    bool status;
    const std::string error_if_false;
};


using str = std::string;


class RabbitMQClient {
public:
    RabbitMQClient(const str& uri, Asyncio* asyncio);

    bool pingSync();
    // проверка наличия L4 связи с брокером
    void pingAsync(AMQP::SuccessCallback& on_success, const AMQP::ErrorCallback& on_failure) noexcept;
    bool pingQueueSync(str queue_name) noexcept(false);
    void pingQueueAsync(str queue_name, AMQP::SuccessCallback f1, AMQP::ErrorCallback f2) noexcept(false);

    std::shared_ptr<AMQP::TcpChannel> GetChannel();
    
    bool sendMessageToQueueSync(str text, const str& queue_name) noexcept(false);
    std::shared_ptr<AMQP::TcpChannel> GetConsumerChannel();
    void DeclareQueue(str queue_name, int flags) noexcept(false);
    template<typename onMessage, typename onError, typename onSuccess>
    void StartConsumeRoutine(
        str queue,
        onMessage&& message_callback,
        onError&& error_callback,
        onSuccess&& success_callback
    ) {
        auto consume_channel = this->GetConsumerChannel();

        auto message = std::forward<onMessage>(message_callback);
        auto error = std::forward<onError>(error_callback);
        auto success = std::forward<onSuccess>(success_callback);

        this->asyncio->runTaskAsync([
            consume_channel,
            queue = std::move(queue),
            message = std::move(message),
            error = std::move(error),
            success = std::move(success)
        ]() mutable {

            auto& consumer = consume_channel->consume(queue);
            consumer.onError(std::move(error));
            consumer.onMessage(std::move(message));
            consumer.onSuccess(std::move(success));
            
        }, "RabbitMQClient::StartConsumeRoutine");
    }
    private:
    void _create_queue(str queue_name, int flags) noexcept(false);
    AMQP::DeferredQueue& _create_queue_async(str queue_name, int flags);
    str _bind_queue(str exchange_name, str queue_name) noexcept(false);
    void _bind_queue_async(str exchange_name, str queue_name, AMQP::SuccessCallback&& fn1, AMQP::ErrorCallback&& fn2);
    bool _produce_message_json(str text, str routing_key, str exchange);
    void _throwable_deferred_function(
    AMQP::Deferred& deferred,
    std::shared_ptr<std::promise<ResultOfAMPQOps>> promise,
    std::string what);


    AMQP::LibEvHandler handler;
    std::shared_ptr<AMQP::TcpConnection> connection;
    std::shared_ptr<AMQP::TcpChannel> channel;
    std::shared_ptr<AMQP::TcpChannel> consumer_channel;
    Asyncio* asyncio = nullptr;
    std::atomic<bool> channel_is_dead = true;
    std::atomic<bool> channel_consumer_is_dead = true;
};
#endif