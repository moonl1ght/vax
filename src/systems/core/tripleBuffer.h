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
        if (_readyIndex.load(std::memory_order_relaxed) & FreshBit) {
            _readIndex = _readyIndex.exchange(_readIndex, std::memory_order_acq_rel) & IndexMask;
        }
        return _slots[_readIndex];
    }

  private:
    static constexpr std::size_t IndexMask = 0b011;
    static constexpr std::size_t FreshBit = 0b100;

    std::array<T, 3> _slots;
    std::size_t _writeIndex = 0;
    std::size_t _readIndex = 1;
    std::atomic<std::size_t> _readyIndex = 2;

    T& _beginWrite() noexcept { return _slots[_writeIndex]; }

    void _endWrite() noexcept {
        _writeIndex = _readyIndex.exchange(_writeIndex | FreshBit, std::memory_order_acq_rel) & IndexMask;
    }
};

} // namespace vax::core