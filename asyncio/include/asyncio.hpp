#ifndef H_ASYNCIO_HPP
#define H_ASYNCIO_HPP

#include <ev.h>
#include <functional>
#include <mutex>
#include <queue>
#include <thread>
#include <future>
#include <string>
#include <type_traits>
#include <utility>
#include <chrono>
#include <functional>
#define ASYNC_WAIT_TIMEOUT_SECONDS 5
#include "../../beautiful_console/console.hpp"
using str = std::string;
extern Console console;
class Asyncio {
public:
    Asyncio(struct ev_loop* loop = EV_DEFAULT);
    ~Asyncio();
    template<typename Func>
    void runTaskAsync(Func&& function, str func_name) {
        auto task = std::move(function);
        {
            std::lock_guard<std::mutex> lock(this->_mutex);
            this->func_queue.push(std::move(task));
        }
        ev_async_send(this->ev, &this->async_watcher);
    }

    template<typename Func, typename... Args>
    std::invoke_result_t<Func, Args...>
    runTaskSync(Func&& function, str func, double timeout = ASYNC_WAIT_TIMEOUT_SECONDS, Args&&... argument)
    {
        using Return = std::invoke_result_t<Func, Args...>;

        if (isAsyncioThread()) {
            return std::invoke(
                std::forward<Func>(function),
                std::forward<Args>(argument)...);
        }   

        auto promise = std::make_shared<std::promise<Return>>();
        auto future = promise->get_future();

        auto task = std::bind(
            std::forward<Func>(function),
            std::forward<Args>(argument)...
        );

        runTaskAsync([promise, task = std::move(task)]() mutable {
            try {
                if constexpr (std::is_void_v<Return>) {
                    task();
                    promise->set_value();
                }
                else {
                    promise->set_value(task());
                }
            }
            catch (...) {
                promise->set_exception(std::current_exception());
            }
        }, func);

        if (future.wait_for(std::chrono::milliseconds(int(timeout * 1000)))
            != std::future_status::ready)
        {
            throw std::runtime_error(
                "[runTaskSync] Timeout in function " + func
            );
        }

        return future.get();
    }

    bool isAsyncioThread();

    std::thread run_loop();
    struct ev_loop* get_ev_loop();
    void stop();
    private:
    static void executor(struct ev_loop *loop, ev_async *w, int revents);
    struct ev_loop* ev;
    ev_async async_watcher;
    std::thread::id thread_id{};
    mutable std::mutex thread_id_mutex;
    static std::mutex _mutex;
    static std::queue<std::function<void()>> func_queue;
};

#endif
