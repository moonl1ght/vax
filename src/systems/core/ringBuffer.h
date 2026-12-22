#pragma once

#include <atomic>
#include <cstddef>
#include <optional>

namespace vax::core {

template <typename T, std::size_t Capacity> class RingBuffer {

  public:
    RingBuffer() noexcept = default;
    ~RingBuffer() = default;

    RingBuffer(const RingBuffer&) = delete;
    RingBuffer(RingBuffer&&) noexcept = delete;
    RingBuffer& operator=(const RingBuffer&) = delete;
    RingBuffer& operator=(RingBuffer&&) noexcept = delete;

    bool push(const T& value) noexcept { return _push(value); }

    bool push(T&& value) noexcept { return _push(std::move(value)); }

    std::optional<T> pop() noexcept {
        const std::size_t head = _head.load(std::memory_order_relaxed);

        if (head == _tail.load(std::memory_order_acquire)) {
            return std::nullopt;
        }

        T value = std::move(_buffer[head]);

        _head.store((head + 1) % BufferSize, std::memory_order_release);
        return value;
    }

    bool isEmpty() const noexcept {
        return _head.load(std::memory_order_acquire) == _tail.load(std::memory_order_acquire);
    }

    bool isFull() const noexcept {
        const std::size_t nextTail = (_tail.load(std::memory_order_acquire) + 1) % BufferSize;
        return nextTail == _head.load(std::memory_order_acquire);
    }

  private:
    static constexpr std::size_t BufferSize = Capacity + 1;

    std::array<T, Capacity + BufferSize> _buffer;
    alignas(64) std::atomic<std::size_t> _head{0};
    alignas(64) std::atomic<std::size_t> _tail{0};

    template <typename U> bool _push(U&& value) {
        const std::size_t tail = _tail.load(std::memory_order_relaxed);
        const std::size_t nextTail = (tail + 1) % BufferSize;

        if (nextTail == _head.load(std::memory_order_acquire)) {
            return false;
        }
        _buffer[tail] = std::forward<U>(value);

        _tail.store(nextTail, std::memory_order_release);
        return true;
    }
};

} // namespace vax::core