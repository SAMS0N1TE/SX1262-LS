<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/media/SX1262-LS-banner-dark.png">
    <source media="(prefers-color-scheme: light)" srcset="docs/media/SX1262-LS-banner-light.png">
    <img src="docs/media/SX1262-LS-banner-light.png" alt="SX1262-LS" width="900">
  </picture>
</p>

> **MIT licensed.** Fork it, modify it, or build it into your own products, just keep the copyright notice. See [LICENSE](LICENSE).

**Raw I/Q out of a stock SX1262: 125,000 complex samples/s over two standard SPI pins.**

The SX1262's raw I/Q output was discovered by [Jefferson Pimenta](https://github.com/jeffersonpimenta/sx1262-re). This repo contains our C11 decoder for the stream, a continuous FSK/FM transmitter, and bench measurements of the chip.

[![License: MIT](https://img.shields.io/badge/license-MIT-blue)](LICENSE)
[![Status: Experimental](https://img.shields.io/badge/status-experimental-orange)](docs/results.md#not-proven)
[![Library: C11](https://img.shields.io/badge/library-C11-informational)](docs/getting-started.md)

[Getting started](docs/getting-started.md) · [How the I/Q works](docs/iq.md) · [All guides](docs/README.md) · [LakeShark](https://github.com/SAMS0N1TE/LakeShark)

## Findings

- **Amplitude recovery from 1-bit I/Q:** Because the output pins only carry sign bits, hard limiting flattens every signal to the same level. The decoder recovers relative amplitude from the share of total power landing inside the channel, tracking a linear receiver within roughly 2 dB up to 18 dB above the noise floor in simulation. [Undoing the limiter](docs/iq.md#undoing-the-limiter)
- **Full `0x0587` pin characterization:** Tested all 16 values of the low nibble of register `0x0587` while sampling both pins at up to 80 MS/s. [Pins](docs/pins.md)
- **Gapless FSK and FM transmit:** Updating the frequency deviation register on the fly during a continuous packet lets the chip transmit FSK and narrow FM with no break, verified up to 892 ms straight so far. [Transmitting](docs/transmit.md)
- **Faster spectrum sweep:** Retuning directly in receive mode without dropping back through standby cuts per-bin time from 1140 µs down to 900 µs and reads 14 to 18 dB higher on a steady carrier. [Results](docs/results.md#sweep)
- **Tuning range past the datasheet:** The synthesizer locks from 37 to 1447 MHz and from 2624 to 3494 MHz. [Range and gain](research/range-and-gain/README.md)

| | |
| --- | --- |
| **125 kS/s** | 467 kHz RX filter, 1 MS/s sign stream, 16-bit complex I/Q output; ran 16 s over Wi-Fi with zero dropped pairs. |
| **31.25 kS/s** | 117.3 kHz RX filter, 250 kS/s sign stream; lower host overhead when monitoring a single narrow channel. |
| **Receive** | Decodes 2-FSK, OOK, 4FSK, GMSK, and LoRa directly from the stream. |
| **Transmit** | Constant-envelope FSK, GFSK, 4FSK, and narrow FM in the ISM bands. |
| **No hardware changes** | Runs over MISO and BUSY, pins any normal SX1262 driver already uses. |

[![One 4800 baud test packet from the SX1262: envelope, spectrum, frequency trace with bits, waterfall](docs/images/fsk-decode.png)](docs/results.md)

*A 4800-baud test packet at 433.92 MHz recorded on an SX1262. The capture lives in [`tests/data`](tests/data), and the test suite decodes all four complete packets from it.*

[![What the signs keep of a signal's level: as they come, with the limiter undone, and a linear receiver](docs/images/level.png)](docs/iq.md#undoing-the-limiter)

*Simulated using [`research/one-bit/limiter.py`](research/one-bit/limiter.py).*

## How it works

[![BUSY is a 16 MHz clock, MISO is I while it is high and Q while it is low](docs/images/pins.svg)](docs/iq.md)

Writing `0xE4` to register `0x0587` turns BUSY into a 16 MHz clock and puts the 1-bit sign of I and Q onto MISO (I while BUSY is high, Q while low). The host samples both pins, runs majority voting, mixes down, and filters the stream into 16-bit complex I/Q.

## State

| Item | Status | Guide |
| --- | --- | --- |
| Sign I/Q on MISO and BUSY | Published by Jefferson Pimenta, verified over the air here | [I/Q](docs/iq.md) |
| 125 kS/s and 31.25 kS/s decoders | Verified over the air | [Results](docs/results.md) |
| Undoing the limiter | Simulated; 9 dB measured on a test packet | [I/Q](docs/iq.md#undoing-the-limiter) |
| Pin table for `0x0587` | Bench-measured | [Pins](docs/pins.md) |
| Continuous FSK and FM transmit | Verified over the air and captured on a HackRF | [Transmitting](docs/transmit.md) |
| Range, gain, and filter codes | Measured on one board | [Range and gain](research/range-and-gain/README.md) |
| AM from sign bits | Simulated, poor quality (8 dB SINAD max) | [One bit](research/one-bit/README.md) |
| AM from power readings | Simulated (26 dB SINAD at 30 dB SNR) | [One bit](research/one-bit/README.md) |
| Converter bits (`0x47`) | Published by Jefferson Pimenta, not tested here yet | [Pins](docs/pins.md) |
| Reception below 150 MHz | Only the chip's internal 96 MHz line seen so far, no external signal confirmed | [Results](docs/results.md#not-proven) |

## Start here

- **Build and test the library:** [Getting started](docs/getting-started.md)
- **Wire it to your own microcontroller:** [Getting started](docs/getting-started.md#on-a-board)
- **Look up a register:** [Registers](docs/registers.md)

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

> [!WARNING]
> Do not probe unknown SPI commands on an SX126x, as some opcodes can permanently write one-time programmable memory.

## Credits and license

### sx1262-re by Jefferson Pimenta

The SX1262 raw I/Q technique comes from [Jefferson Pimenta](https://github.com/jeffersonpimenta)'s MIT-licensed [sx1262-re](https://github.com/jeffersonpimenta/sx1262-re). This repo uses several findings from his project, while all code here is our own implementation:

- Register `0x0587` modes for sign I/Q (`0x44`) and converter bits (`0x47`)
- Sign output rates for each filter bandwidth
- Fast power readings from `0x08BE`, gain control at `0x089F`, and live RX retuning through `0x088B` to `0x088E`

His [project notes](https://github.com/jeffersonpimenta/sx1262-re/blob/master/docs/STATE.md) go much deeper into the chip's internals.

### sx1262-adsb by antirez

[Salvatore Sanfilippo](https://github.com/antirez)'s MIT-licensed [sx1262-adsb](https://github.com/antirez/sx1262-adsb) receives 1090 MHz ADS-B aircraft signals on an SX1262 by polling internal power readings every 0.75 µs (no code from that project is included here).

### Also

Register names in the tables follow [RadioLib](https://github.com/jgromes/RadioLib) where defined.

Developed for [LakeShark](https://github.com/SAMS0N1TE/LakeShark); our LR2021 work lives in [lr2021-sdr](https://github.com/SAMS0N1TE/lr2021-sdr).

Licensed under the [MIT License](LICENSE), with upstream copyright notices in [NOTICE.md](NOTICE.md).
