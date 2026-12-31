# Getting started

[Guides](README.md) / Getting started

**The library is plain C11 with no allocation. It needs CMake 3.18+ and gcc or clang.**

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

| Test | Checks |
| --- | --- |
| `iq` | The SPI bytes, the pins going back, the reset when they do not |
| `wide`, `narrow` | Offset, side, level and filter with modelled pins |
| `fsk_bits` | Clean, off tune, upside down, signs only, a minute of noise, and a real SX1262 recording |
| `freq` | Frequency values from I/Q, and the register writes |

## Files

| File | What it does |
| --- | --- |
| [`sx1262_iq.h`](../include/sx1262_iq.h) | Turns the sign output on and off over SPI |
| [`sx1262_wide.h`](../include/sx1262_wide.h) | Pins at 10 MS/s to I/Q at 125 kS/s |
| [`sx1262_narrow.h`](../include/sx1262_narrow.h) | Pins at 5 MS/s to I/Q at 31.25 kS/s |
| [`fsk_bits.h`](../include/fsk_bits.h) | 2-FSK bits and a 32-bit sync word from I/Q |
| [`sx1262_freq.h`](../include/sx1262_freq.h) | I/Q to deviation register values for sending |
| [`tools/sx1262_decode.c`](../tools/sx1262_decode.c) | Pin samples to an I/Q file on a computer |

## On a board

You need the SX1262's SPI pins, BUSY and reset, and a peripheral that samples two pins at 5 or 10 MHz into memory.
We use the parallel capture of an ESP32-P4 on a LilyGO T-Display-P4. DIO1 is not needed.

| Pin | Sample bit |
| --- | --- |
| MISO | 0 |
| BUSY | 1 |

Four samples go into a byte, the first in the low bits. The wide path is 2.5 MB/s.

1. Set the chip up as for any FSK receive: regulator, DIO2 switch, TCXO on DIO3, calibration. We also set the boosted gain, `0x08AC = 0x96`.
2. `sx1262_iq_tune(&s, 433920000, true)`
3. Wait `SX1262_IQ_SETTLE_US` (6 ms). Shorter waits gave a bad start.
4. `sx1262_iq_on(&s)`, then start sampling.
5. Hand each full buffer to `sx_wide_block`, 20 bytes for each I/Q pair.
6. `sx1262_iq_off(&s)` before any other SPI command. BUSY is a clock until then.

`sx1262_iq.c` has only run against the fake chip in the tests. The same byte sequence runs on the board in LakeShark.

Next: [Raw I/Q](iq.md) · [Pins](pins.md)
