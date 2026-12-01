# p4-usb-hs-la

High-speed logic analyzer and capture pipeline scaffold targeting **ESP32-P4** (USB 2.0 High-Speed 480 Mbps, up to 32 MB PSRAM ring buffering, and `sigrok` / `PulseView` `.sr` export).

## Architecture Overview

* **PSRAM Ring Buffer (`src/psram_ring.hpp`):** Lock-friendly circular sample buffer sized for multi-megabyte captures in external PSRAM with wraparound and trigger-offset tracking.
* **Run-Length Encoder (`src/rle_codec.hpp`):** Compresses repeated logic states into compact run tokens to extend capture window depth before streaming over USB High-Speed.
* **sigrok `.sr` Archive Builder (`src/sigrok_sr.hpp`):** Packs `version` metadata and binary logic chunks (`logic-1-1` / `logic-1-2`) into a standard ZIP (`.sr`) container readable in **PulseView** and `sigrok-cli`.
* **Host Verification Test (`tests/test_la_host.cpp`):** Generates synthetic digital waveforms (clock/data pulses), runs RLE compression, writes `/tmp/capture_test.sr`, and verifies archive integrity.

## Quick Host Test (Linux / WSL2)

```bash
g++ -std=c++17 -O2 -Wall -Wextra -Isrc tests/test_la_host.cpp -o build/test_la_host
./build/test_la_host
```

## Status

* Host ring buffer, RLE codec, `.sr` archive writer, and CI check ready; ESP32-P4 USB High-Speed PHY / DMA capture driver integration pending hardware arrival.
