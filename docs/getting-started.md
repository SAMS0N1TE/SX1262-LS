# Getting started

[Guides](README.md) / Getting started

**The library is plain C11 without dynamic allocation and builds with CMake 3.18+ and gcc or clang.**

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

| Test | Checks |
| --- | --- |
| `iq` | SPI sequences, pin restore, and the reset fallback |
| `wide`, `narrow` | Frequency offset, sideband, level and filter response with simulated pins |
| `fsk_bits` | Clean, off-frequency, inverted, hard-limited and noise-only input, plus an SX1262 recording |
| `freq` | Deviation values from I/Q, and the register writes |

## Files

| File | What it does |
| --- | --- |
| [`sx1262_iq.h`](../include/sx1262_iq.h) | Enables and disables the I/Q output over SPI |
| [`sx1262_wide.h`](../include/sx1262_wide.h) | Pins at 10 MS/s to I/Q at 125 kS/s |
| [`sx1262_narrow.h`](../include/sx1262_narrow.h) | Pins at 5 MS/s to I/Q at 31.25 kS/s |
| [`fsk_bits.h`](../include/fsk_bits.h) | 2-FSK bit slicer with a 32-bit sync word |
| [`sx1262_freq.h`](../include/sx1262_freq.h) | I/Q to deviation register values for transmit |
| [`tools/sx1262_decode.c`](../tools/sx1262_decode.c) | Pin samples to an I/Q file on a computer |

## On a board

You need the SX1262's SPI pins, BUSY and reset, and a peripheral that samples two pins at 5 or 10 MHz into memory.
We use the parallel capture peripheral (PARLIO) of an ESP32-P4 on a LilyGO T-Display-P4. DIO1 is not needed.

| Pin | Sample bit |
| --- | --- |
| MISO | 0 |
| BUSY | 1 |

Samples are packed four to a byte, first sample in the low bits, which makes the wide path 2.5 MB/s.

1. Configure the chip for FSK receive: regulator, DIO2 as RF switch, TCXO on DIO3, calibration. We also enable boosted gain with `0x08AC = 0x96`.
2. `sx1262_iq_tune(&s, 433920000, true)`
3. Wait `SX1262_IQ_SETTLE_US` (6 ms). Shorter delays corrupted the start of the stream.
4. `sx1262_iq_on(&s)`, then start sampling.
5. Pass each full buffer to `sx_wide_block`, which consumes 20 bytes per I/Q sample.
6. `sx1262_iq_off(&s)` before any other SPI command. Until then BUSY carries the clock and cannot be polled.

In this form `sx1262_iq.c` has only been tested against a simulated chip. LakeShark uses the same byte sequence on hardware.

Next: [Raw I/Q](iq.md) · [Pins](pins.md)
