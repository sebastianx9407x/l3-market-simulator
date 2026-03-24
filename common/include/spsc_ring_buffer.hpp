#pragma once

#include <atomic>
#include <cstddef>
#include <new>

namespace ipc {

template <typename T, size_t N>
class SPSCRingBuffer {
    static_assert(N > 0 && (N & (N - 1)) == 0, "N must be a power of 2");
    static_assert(std::is_trivially_copyable_v<T>);
    static_assert(std::atomic<std::size_t>::is_always_lock_free);

  private:
    T ring_[N];

    alignas(std::hardware_destructive_interference_size) std::atomic<std::size_t> pushCursor_{};
    alignas(std::hardware_destructive_interference_size) std::size_t cachedPopCursor_{};
    alignas(std::hardware_destructive_interference_size) std::atomic<std::size_t> popCursor_{};
    alignas(std::hardware_destructive_interference_size) std::size_t cachedPushCursor_{};

    char padding_[std::hardware_destructive_interference_size - sizeof(std::size_t)];

    static auto full(std::size_t pushCursor, std::size_t popCursor) { return (pushCursor - popCursor) == N; }
    static auto empty(std::size_t pushCursor, std::size_t popCursor) { return pushCursor == popCursor; }
    auto        element(std::size_t cursor) { return &ring_[cursor & (N - 1)]; }

  public:
    SPSCRingBuffer()  = default;
    ~SPSCRingBuffer() = default;

    SPSCRingBuffer(const SPSCRingBuffer&)            = delete;
    SPSCRingBuffer& operator=(const SPSCRingBuffer&) = delete;
    SPSCRingBuffer(SPSCRingBuffer&&)                 = delete;
    SPSCRingBuffer& operator=(SPSCRingBuffer&&)      = delete;

    constexpr auto capacity() const { return N; }
    auto           size() const { return pushCursor_ - popCursor_; }
    auto           empty() const { return size() == 0; };
    auto           full() const { return size() == capacity(); };

    auto push(const T& item) {
        auto pushCursor = pushCursor_.load(std::memory_order_relaxed);
        if (full(pushCursor, cachedPopCursor_)) {
            cachedPopCursor_ = popCursor_.load(std::memory_order_acquire);
            if (full(pushCursor, cachedPopCursor_)) {
                return false;
            }
        }

        ring_[pushCursor & (N - 1)] = item;
        pushCursor_.store(pushCursor + 1, std::memory_order_release);
        return true;
    }
    auto pop(T& item) {
        auto popCursor = popCursor_.load(std::memory_order_relaxed);
        if (empty(cachedPushCursor_, popCursor)) {
            cachedPushCursor_ = pushCursor_.load(std::memory_order_acquire);
            if (empty(cachedPushCursor_, popCursor)) {
                return false;
            }
        }

        item = ring_[popCursor & (N - 1)];
        popCursor_.store(popCursor + 1, std::memory_order_release);
        return true;
    }
};

} // namespace ipc
