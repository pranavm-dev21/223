#pragma once
#include <atomic>
#include <vector>
#include <cstddef>
#include <cstdint>

namespace flowdictate::audio {

/**
 * Lock-free Single-Producer Single-Consumer ring buffer.
 * Producer: Audio callback (high-priority, real-time thread)
 * Consumer: Whisper worker thread
 * 
 * Properties:
 * - No mutexes, no syscalls in hot path
 * - Old audio overwritten naturally (wrap-around)
 * - Power-of-two size for fast modulo via bitmask
 */
template<typename T>
class LockFreeSPSCBuffer {
public:
    explicit LockFreeSPSCBuffer(size_t capacity) 
        : capacity_(nextPowerOfTwo(capacity))
        , mask_(capacity_ - 1)
        , buffer_(capacity_)
        , head_(0)
        , tail_(0) 
    {}

    /**
     * Producer: Push samples into buffer.
     * Returns number of samples actually written (may be less than requested if full).
     * Thread-safe for single producer only.
     */
    size_t push(const T* data, size_t count) {
        size_t written = 0;
        size_t head = head_.load(std::memory_order_relaxed);
        
        for (size_t i = 0; i < count; ++i) {
            size_t next_head = (head + 1) & mask_;
            
            // If buffer is full, overwrite oldest (tail advances)
            if (next_head == tail_.load(std::memory_order_acquire)) {
                // Overwrite mode: advance tail to drop oldest frame
                tail_.store((tail_.load(std::memory_order_relaxed) + 1) & mask_, 
                           std::memory_order_release);
            }
            
            buffer_[head] = data[i];
            head = next_head;
            head_.store(head, std::memory_order_release);
            ++written;
        }
        
        return written;
    }

    /**
     * Consumer: Pop samples from buffer.
     * Returns number of samples actually read.
     * Thread-safe for single consumer only.
     */
    size_t pop(T* data, size_t count) {
        size_t read = 0;
        size_t tail = tail_.load(std::memory_order_relaxed);
        
        for (size_t i = 0; i < count; ++i) {
            if (tail == head_.load(std::memory_order_acquire)) {
                // Buffer empty
                break;
            }
            
            data[i] = buffer_[tail];
            tail = (tail + 1) & mask_;
            tail_.store(tail, std::memory_order_release);
            ++read;
        }
        
        return read;
    }

    size_t size() const {
        size_t head = head_.load(std::memory_order_acquire);
        size_t tail = tail_.load(std::memory_order_acquire);
        return (head - tail) & mask_;
    }

    bool empty() const {
        return head_.load(std::memory_order_acquire) == 
               tail_.load(std::memory_order_acquire);
    }

    size_t capacity() const { return capacity_; }

private:
    static size_t nextPowerOfTwo(size_t n) {
        if (n == 0) return 1;
        --n;
        n |= n >> 1;
        n |= n >> 2;
        n |= n >> 4;
        n |= n >> 8;
        n |= n >> 16;
        if constexpr (sizeof(size_t) >= 8) {
            n |= n >> 32;
        }
        return ++n;
    }

    const size_t capacity_;
    const size_t mask_;
    std::vector<T> buffer_;
    std::atomic<size_t> head_; // Producer writes here
    std::atomic<size_t> tail_; // Consumer reads here
};

} // namespace flowdictate::audio
