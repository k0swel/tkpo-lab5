#include "include/asyncio.hpp"
#include <exception>
std::mutex Asyncio::_mutex;
std::queue<std::function<void()>> Asyncio::func_queue;

Asyncio::Asyncio(struct ev_loop* loop) : ev(loop) {
    ev_async_init(&this->async_watcher, &Asyncio::executor);
    this->async_watcher.data = this;
    ev_async_start(this->ev, &this->async_watcher);
}

bool Asyncio::isAsyncioThread() {
    std::lock_guard<std::mutex> lock(this->thread_id_mutex);
    return std::this_thread::get_id() == this->thread_id;
}

Asyncio::~Asyncio() {
    ev_async_stop(this->ev, &this->async_watcher);
}

std::thread Asyncio::run_loop() {
    return std::thread([this]() {
        {
            std::lock_guard<std::mutex> lock(this->thread_id_mutex);
            this->thread_id = std::this_thread::get_id();
        }
        ev_run(this->ev, 0);
    });
}

void Asyncio::executor(struct ev_loop* loop, ev_async* w, int revents) {
    std::queue<std::function<void()>> local_queue;
    {
        std::lock_guard<std::mutex> lock(_mutex);
        std::swap(local_queue, func_queue);
    }

    while (!local_queue.empty()) {
        auto task = std::move(local_queue.front());
        local_queue.pop();
        try { task(); }
        catch (const std::exception& e) { console.PrintError(std::string("Asyncio task failed: ") + e.what()); }
        catch (...) { console.PrintError("Asyncio task failed with an unknown exception"); }
    }
}

void Asyncio::stop() {
    this->runTaskAsync([loop = this->ev]() { ev_break(loop, EVBREAK_ALL); }, "Asyncio::stop()");
}

struct ev_loop* Asyncio::get_ev_loop() {
    return this->ev;
}

