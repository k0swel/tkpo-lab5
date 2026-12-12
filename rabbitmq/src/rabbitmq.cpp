#include <string>
#include <memory>
#include <chrono>
#include <future>
#include <cstdio>

#include "../include/rabbitmq.hpp"
#include "ev.h"
#include "../../asyncio/include/asyncio.hpp"
#include <nlohmann/json.hpp>
#include <thread>
#include <utility>
#include <stdexcept>
#include "../../beautiful_console/console.hpp"
#include "../../phone/include/repository/phone_repository.hpp"
#define HOST "10.0.0.2"
#define PORT "5672"

#define STRINGIFY_IMPL(x) #x
#define STRINGIFY(x) STRINGIFY_IMPL(x)

#define AMPQ_WAIT_TIMEOUT_SECONDS 5

extern Console console;
extern PhoneRepository repository;
extern Asyncio loop;

void throw_errors(std::string err_text, std::string info) {
    if (err_text.find("NOT_FOUND") != std::string::npos && err_text.find("queue") != std::string::npos) {
        std::string error_text = "A queue " + info + " does not exists (404)";
        throw RabbitMQErrors::QueueDoesNotExists(error_text);
    }
    if (err_text.find("NOT_FOUND") != std::string::npos && err_text.find("exchange") != std::string::npos) {
        std::string error_text = "A exchange " + info + " does not exists (404)";
        throw RabbitMQErrors::EchangeDoesNotExists(error_text);
    }
    if (err_text.find("deprecated") != std::string::npos) {
        std::string error_text = "Deprecated feature (" + info + ")";
        throw RabbitMQErrors::DeprecatedFeature(error_text);
    }
}



// функцию безопасно вызывать из основного потока
void RabbitMQClient::_throwable_deferred_function(
    AMQP::Deferred& deferred,
    std::shared_ptr<std::promise<ResultOfAMPQOps>> promise,
    std::string what)
{
    deferred
        .onSuccess([promise]() {
            promise->set_value(
                ResultOfAMPQOps{.status = true}
            );
        })
        .onError([promise, what](const char* msg) {
            std::string error_msg =
                "[amqp " + what + "] " + msg + "\n";

            promise->set_value(
                ResultOfAMPQOps{
                    .status = false,
                    .error_if_false = error_msg
                }
            );
        });
}


// функцию можно вызывать из любого потока
std::shared_ptr<AMQP::TcpChannel> RabbitMQClient::GetChannel() {
    return asyncio->runTaskSync([this]() -> std::shared_ptr<AMQP::TcpChannel> {
        if (!channel_is_dead.load() && channel) return channel;

        auto stale_channel = std::move(channel);
        channel.reset();
        (void)stale_channel; 

        auto created = std::make_shared<AMQP::TcpChannel>(connection.get());
        channel = created;
        const std::weak_ptr<AMQP::TcpChannel> weak_channel = created;

        created->onError([this, weak_channel](const char* msg) {
            auto failed = weak_channel.lock();
            // Callback старого канала не должен инвалидировать новый.
            if (failed && channel == failed) {
                channel_is_dead.store(true);
                console.PrintError("Ошибка канала: " + std::string(msg));
            }
        });
        created->onReady([this, weak_channel]() {
            auto ready = weak_channel.lock();
            if (ready && channel == ready) channel_is_dead.store(false);
        });

        channel_is_dead.store(false);
        return created;
    }, "GetChannel()");
}

std::shared_ptr<AMQP::TcpChannel> RabbitMQClient::GetConsumerChannel() {
    return asyncio->runTaskSync([this]() -> std::shared_ptr<AMQP::TcpChannel> {
        if (!channel_consumer_is_dead.load() && consumer_channel) return consumer_channel;

        auto stale_channel = std::move(consumer_channel);
        consumer_channel.reset();
        (void)stale_channel; // удерживаем старый объект до конца задачи event loop

        auto created = std::make_shared<AMQP::TcpChannel>(connection.get());
        consumer_channel = created;
        const std::weak_ptr<AMQP::TcpChannel> weak_channel = created;

        created->onError([this, weak_channel](const char* msg) {
            auto failed = weak_channel.lock();
            if (failed && consumer_channel == failed) {
                channel_consumer_is_dead.store(true);
                console.PrintError("Ошибка consumer-канала: " + std::string(msg));
            }
        });
        created->onReady([this, weak_channel]() {
            auto ready = weak_channel.lock();
            if (ready && consumer_channel == ready) channel_consumer_is_dead.store(false);
        });

        channel_consumer_is_dead.store(false);
        return created;
    }, "GetConsumerChannel()");
}

// функцию безопасно вызывать из основного потока
bool RabbitMQClient::sendMessageToQueueSync(str text, const str& queue_name) {
    try {
        return _produce_message_json(std::move(text), queue_name, AMPQ_DIRECT);
    } catch (const RabbitMQErrors::QueueDoesNotExists&) {
        _create_queue(queue_name, AMQP::autodelete | AMQP::durable);
        _bind_queue(AMPQ_DIRECT, queue_name);
        return _produce_message_json(std::move(text), queue_name, AMPQ_DIRECT);
    }
}

// функцию безопасно вызывать из основного потока
void RabbitMQClient::_create_queue(str queue_name, int flags)
{
    if (asyncio->isAsyncioThread()) throw std::logic_error("_create_queue cannot wait inside the event-loop thread");
    auto channel = GetChannel();

    if (!channel)
        throw std::runtime_error("Channel is nullptr");

    auto promise =
        std::make_shared<std::promise<ResultOfAMPQOps>>();

    auto future = promise->get_future();
    if (!loop.isAsyncioThread()) {
        loop.runTaskSync(
            [this, channel, queue_name, flags, promise]() {
                auto& deferred =
                    channel->declareQueue(queue_name, flags);
                _throwable_deferred_function(
                    deferred,
                    promise,
                    "_create_queue"
                );
            },
            "_create_queue"
        );
    }
    // else {
    //     [this, channel, queue_name, flags, promise]() {
    //             auto& deferred =
    //                 channel->declareQueue(queue_name, flags);
    //             _throwable_deferred_function(
    //                 deferred,
    //                 promise,
    //                 "_create_queue"
    //             );
    //         }();
    // }

    if (future.wait_for(std::chrono::seconds(AMPQ_WAIT_TIMEOUT_SECONDS)) != std::future_status::ready)
        throw std::runtime_error("Timeout while declaring queue " + queue_name);
    auto result = future.get();

    if (!result.status)
        throw_errors(result.error_if_false, queue_name);
}
// функцию безопасно вызывать из основного потока
str RabbitMQClient::_bind_queue(str exchange_name, str queue_name) noexcept(false) {
    if (asyncio->isAsyncioThread()) throw std::logic_error("_bind_queue cannot wait inside the event-loop thread");
    auto channel = GetChannel();
    const str routing_key = AMPQ_BIND_NAME(queue_name);
    auto promise = std::make_shared<std::promise<ResultOfAMPQOps>>();
    auto future = promise->get_future();
    asyncio->runTaskSync([this, channel, exchange_name, queue_name, routing_key, promise]() {
        auto& deferred = channel->bindQueue(exchange_name, queue_name, routing_key);
        _throwable_deferred_function(deferred, promise, "_bind_queue");
    }, "_bind_queue");
    if (future.wait_for(std::chrono::seconds(AMPQ_WAIT_TIMEOUT_SECONDS)) != std::future_status::ready)
        throw std::runtime_error("Timeout while binding queue " + queue_name);
    const auto result = future.get();
    if (!result.status) throw_errors(result.error_if_false, queue_name);
    return routing_key;
}

// функцию безопасно вызывать из основного потока
void RabbitMQClient::_bind_queue_async(str exchange_name, str queue_name, AMQP::SuccessCallback&& fn1, AMQP::ErrorCallback&& fn2) {
    auto channel = GetChannel();
    loop.runTaskAsync([this, exchange_name, queue_name, channel, fn1 = std::move(fn1), fn2 = std::move(fn2)]() mutable {
    str routing_key = AMPQ_BIND_NAME(queue_name);
    channel->bindQueue(exchange_name, queue_name, routing_key).onError(fn2).onSuccess(fn1);
    }, "RabbitMQClient::_bind_queue_async");
}

// функцию безопасно вызывать из основного потока
bool RabbitMQClient::_produce_message_json(str text, str routing_key, str exchange) {
    auto channel = GetChannel();
    auto message = std::make_shared<AMQP::Envelope>(text.c_str(), text.size());
    message->setContentType("application/json");
    return asyncio->runTaskSync([channel, message, routing_key = std::move(routing_key), exchange = std::move(exchange)]() {
        return channel->publish(exchange, routing_key, *message, 0);
    }, "_produce_message_json()");
}

static struct ev_loop* checked_loop(Asyncio* ptr) {
    if (!ptr) throw std::invalid_argument("asyncio is null");
    return ptr->get_ev_loop();
}

RabbitMQClient::RabbitMQClient(const std::string& uri, Asyncio* asyncio)
    : handler(checked_loop(asyncio)), asyncio(asyncio)
{
    AMQP::Address address(uri);   // может бросить при некорректном uri

    this->connection = asyncio->runTaskSync([&]() {
            return std::make_shared<AMQP::TcpConnection>(&handler, address);
    }, "RabbitMQClient()");
    GetChannel();
    GetConsumerChannel();
}

bool RabbitMQClient::pingSync() {
    if (asyncio->isAsyncioThread())
        throw std::logic_error("pingSync cannot wait inside the event-loop thread");

    auto active_channel = GetChannel();
    auto promise = std::make_shared<std::promise<ResultOfAMPQOps>>();
    auto future = promise->get_future();

    asyncio->runTaskSync([this, active_channel, promise]() {
        auto& deferred = active_channel->declareQueue(
            RABBITMQ_SERVICE_QUEUE,
            AMQP::autodelete | AMQP::exclusive
        );
        _throwable_deferred_function(deferred, promise, "pingSync");
    }, "pingSync");

    if (future.wait_for(std::chrono::seconds(AMPQ_WAIT_TIMEOUT_SECONDS)) != std::future_status::ready)
        throw std::runtime_error("Timeout while pinging RabbitMQ");

    const auto result = future.get();
    if (!result.status) {
        throw_errors(result.error_if_false, "pingSync()");
        return false;
    }
    return true;
}

// ФУНКЦИЮ НЕБЕЗПОАСНО ВЫЗЫВАТЬ ИЗ ОСНОВНОГО ПОТОКА
AMQP::DeferredQueue& RabbitMQClient::_create_queue_async(str queue_name, int flags) {
    // Вызывается из event loop; GetChannel() в этом потоке выполняется inline.
    auto active_channel = GetChannel();
    return active_channel->declareQueue(queue_name, flags);
}

// функцию безопасно вызывать из основного потока
void RabbitMQClient::pingQueueAsync(str queue_name, AMQP::SuccessCallback f1, AMQP::ErrorCallback f2) noexcept(false) {
            #define PASSIVE_FLAG AMQP::passive
        loop.runTaskAsync([queue_name, f1 = std::move(f1), f2 = std::move(f2), this]() {
            this->_create_queue_async(queue_name, PASSIVE_FLAG).onSuccess(f1).onError(f2); }, "RabbitMQClient::pingQueueAsync");
        #undef PASSIVE_FLAG
}
// функцию безопасно вызывать из основного потока
bool RabbitMQClient::pingQueueSync(str queue_name) noexcept(false) {
    try {
            #define PASSIVE_FLAG AMQP::passive
            this->_create_queue(queue_name, PASSIVE_FLAG);
            #undef PASSIVE_FLAG
        }
        catch (const RabbitMQErrors::QueueDoesNotExists&) {
            channel_is_dead.store(true);
            return false;
        }
        return true;
        
}
// функцию безопасно вызывать из основного потока
void RabbitMQClient::pingAsync(AMQP::SuccessCallback& on_success, const AMQP::ErrorCallback& on_failure) noexcept {
    loop.runTaskAsync([this, on_success, on_failure]() { this->_create_queue_async(RABBITMQ_SERVICE_QUEUE, AMQP::autodelete | AMQP::exclusive)
        .onSuccess(on_success)
        .onError(on_failure);
    }, "RabbitMQClient::pingAsync()");
}
// функцию НУЖНО вызывать из основного потока
void RabbitMQClient::DeclareQueue(str queue_name, int flags) noexcept(false) {
    bool is_exists = pingQueueSync(queue_name);
    if (is_exists) {
        throw RabbitMQErrors::QueueAlreadyExists("A queue" + queue_name + "already exists");
    }
    _create_queue(queue_name, flags); // throwable
    _bind_queue(AMPQ_DIRECT, queue_name); // throwable
}

// sendMessageToQueueSync
// pingQueueSync
// DeclareQueue