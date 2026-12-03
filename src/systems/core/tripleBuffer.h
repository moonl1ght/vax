#pragma once

#include <array>
#include <atomic>
#include <cstddef>

namespace vax::core {

template <typename T> class TripleBuffer final {
  public:
    explicit TripleBuffer(const T& init) noexcept
        : _slots{init, init, init} {}

    TripleBuffer(const TripleBuffer&) = delete;
    TripleBuffer& operator=(const TripleBuffer&) = delete;
    TripleBuffer(TripleBuffer&&) noexcept = delete;
    TripleBuffer& operator=(TripleBuffer&&) noexcept = delete;

    template <typename WriteFunc> void write(WriteFunc&& writer) noexcept {
        writer(_beginWrite(), _writeIndex);
        _endWrite();
    }

    const T& read() noexcept {
        _readIndex = _readyIndex.exchange(_readIndex, std::memory_order_acq_rel);
        return _slots[_readIndex];
    }

  private:
    std::array<T, 3> _slots;
    std::size_t _writeIndex = 0;
    std::size_t _readIndex = 1;
    std::atomic<std::size_t> _readyIndex = 2;

    T& _beginWrite() noexcept { return _slots[_writeIndex]; }

    void _endWrite() noexcept { _writeIndex = _readyIndex.exchange(_writeIndex, std::memory_order_acq_rel); }
};

} // namespace vax::core