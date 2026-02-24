#pragma once

#include <coroutine>

// Based on https://habr.com/ru/articles/798935/
struct promise;
struct Task : std::coroutine_handle<promise> {
    using promise_type = ::promise;
    std::coroutine_handle<promise_type> handle;
};
struct promise {
    Task get_return_object() { return Task{}; }
    std::suspend_never initial_suspend() noexcept { return {}; }
    std::suspend_never final_suspend() noexcept { return {}; }
    void return_void() {}
    void unhandled_exception() {}
};