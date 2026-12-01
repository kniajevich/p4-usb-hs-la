#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace p4_la {

// Simple byte-level RLE encoder: [run_len_minus_1 (1..255), sample_byte].
// High bit of run_len_minus_1 is reserved here as 0 (max run = 128 samples per token).
inline std::vector<uint8_t> rle_encode(const uint8_t* samples, size_t len) {
    std::vector<uint8_t> out;
    if (!samples || len == 0) {
        return out;
    }
    out.reserve(len / 2 + 16);

    size_t i = 0;
    while (i < len) {
        uint8_t val = samples[i];
        size_t run = 1;
        while (i + run < len && samples[i + run] == val && run < 128) {
            ++run;
        }
        out.push_back(static_cast<uint8_t>(run - 1));
        out.push_back(val);
        i += run;
    }
    return out;
}

inline std::vector<uint8_t> rle_decode(const uint8_t* encoded, size_t len) {
    std::vector<uint8_t> out;
    if (!encoded || len < 2) {
        return out;
    }
    for (size_t i = 0; i + 1 < len; i += 2) {
        size_t run = static_cast<size_t>(encoded[i] & 0x7F) + 1;
        uint8_t val = encoded[i + 1];
        out.insert(out.end(), run, val);
    }
    return out;
}

}  // namespace p4_la
