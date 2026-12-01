#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace p4_la {

// Circular byte buffer modeled for large PSRAM capture pools on ESP32-P4.
class PsramRingBuffer {
public:
    explicit PsramRingBuffer(size_t capacity_bytes)
        : buf_(capacity_bytes > 0 ? capacity_bytes : 1, 0), head_(0), size_(0), total_written_(0) {}

    size_t capacity() const { return buf_.size(); }
    size_t size() const { return size_; }
    uint64_t total_written() const { return total_written_; }

    void clear() {
        head_ = 0;
        size_ = 0;
        total_written_ = 0;
    }

    // Appends samples, overwriting oldest bytes if capacity is exceeded.
    size_t write(const uint8_t* src, size_t len) {
        if (!src || len == 0) {
            return 0;
        }
        const size_t cap = buf_.size();
        if (len >= cap) {
            const uint8_t* tail_src = src + (len - cap);
            for (size_t i = 0; i < cap; ++i) {
                buf_[i] = tail_src[i];
            }
            head_ = 0;
            size_ = cap;
            total_written_ += len;
            return len;
        }

        for (size_t i = 0; i < len; ++i) {
            size_t write_idx = (head_ + size_) % cap;
            if (size_ == cap) {
                head_ = (head_ + 1) % cap;
            } else {
                ++size_;
            }
            buf_[write_idx] = src[i];
        }
        total_written_ += len;
        return len;
    }

    // Reads up to max_len oldest bytes currently stored in the ring.
    size_t read(uint8_t* dst, size_t max_len) {
        if (!dst || max_len == 0 || size_ == 0) {
            return 0;
        }
        const size_t cap = buf_.size();
        const size_t to_read = max_len < size_ ? max_len : size_;
        for (size_t i = 0; i < to_read; ++i) {
            dst[i] = buf_[(head_ + i) % cap];
        }
        head_ = (head_ + to_read) % cap;
        size_ -= to_read;
        return to_read;
    }

private:
    std::vector<uint8_t> buf_;
    size_t head_;
    size_t size_;
    uint64_t total_written_;
};

}  // namespace p4_la
