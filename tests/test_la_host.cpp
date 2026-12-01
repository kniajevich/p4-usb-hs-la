#include "psram_ring.hpp"
#include "rle_codec.hpp"
#include "sigrok_sr.hpp"
#include <cassert>
#include <cstdio>
#include <vector>

int main() {
    using namespace p4_la;

    // Generate 1024 samples with multi-sample intervals so RLE compresses well
    std::vector<uint8_t> raw(1024, 0x00);
    for (size_t i = 0; i < raw.size(); ++i) {
        uint8_t d0 = static_cast<uint8_t>(((i % 32) < 16) ? 0x01u : 0x00u);
        uint8_t d1 = static_cast<uint8_t>(((i % 128) < 16) ? 0x02u : 0x00u);
        raw[i] = static_cast<uint8_t>(d0 | d1);
    }

    auto encoded = rle_encode(raw.data(), raw.size());
    auto decoded = rle_decode(encoded.data(), encoded.size());
    assert(decoded == raw);
    assert(encoded.size() < raw.size());

    PsramRingBuffer ring(512);
    ring.write(raw.data(), raw.size());
    assert(ring.size() == 512);
    assert(ring.total_written() == 1024);

    std::vector<uint8_t> ring_out(512, 0);
    assert(ring.read(ring_out.data(), ring_out.size()) == 512);
    assert(ring.size() == 0);

    bool ok = write_sigrok_sr("/tmp/capture_test.sr", 24000000ULL, 4, raw);
    assert(ok);

    std::fprintf(stderr, "OK: raw=%zuB, rle=%zuB, sr_written=true\n", raw.size(), encoded.size());
    return 0;
}
