<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/media/SX1262-LS-banner-dark.png">
    <source media="(prefers-color-scheme: light)" srcset="docs/media/SX1262-LS-banner-light.png">
    <img src="docs/media/SX1262-LS-banner-light.png" alt="SX1262-LS" width="900">
  </picture>
</p>

> **MIT licensed.** Fork it, modify it, or build it into your own products, just keep the copyright notice. See [LICENSE](LICENSE).

**Raw I/Q out of a stock SX1262: 125,000 complex samples/s from two SPI pins.**

The I/Q output was found by [Jefferson Pimenta](https://github.com/jeffersonpimenta/sx1262-re). This repo has our decoder for it, a sender for FSK and FM, and our measurements of the chip.

[![License: MIT](https://img.shields.io/badge/license-MIT-blue)](LICENSE)
[![Status: Experimental](https://img.shields.io/badge/status-experimental-orange)](docs/results.md#not-proven)
[![Library: C11](https://img.shields.io/badge/library-C11-informational)](docs/getting-started.md)

[Getting started](docs/getting-started.md) · [How the I/Q works](docs/iq.md) · [All guides](docs/README.md) · [LakeShark](https://github.com/SAMS0N1TE/LakeShark)

## Findings

- **Level from one-bit I/Q:** The pins only carry signs, so every signal comes out equally strong. The decoder works the level back out from how much of the power lands in the channel. In simulation it follows a linear receiver within about 2 dB up to 18 dB over the noise. [Undoing the limiter](docs/iq.md#undoing-the-limiter)
- **What each pin setting does:** All 16 values of the low half of `0x0587`, with both pins sampled at up to 80 MS/s. [Pins](docs/pins.md)
- **FSK and FM without a gap:** The deviation register follows the signal while the chip sends one endless packet. The longest piece so far is 892 ms with no break. [Transmitting](docs/transmit.md)
- **Faster sweep:** Retuning without a trip through standby takes 900 µs a bin where it took 1140 µs, and shows 14 to 18 dB more of a steady carrier. [Results](docs/results.md#sweep)
- **Range outside the datasheet:** The synthesizer locks from 37 to 1447 MHz and from 2624 to 3494 MHz. [Range and gain](research/range-and-gain/README.md)

| | |
| --- | --- |
| **125 kS/s** | 467 kHz filter, signs at 1 MS/s, 16-bit I/Q out. 16 s over Wi-Fi with 0 lost pairs. |
| **31.25 kS/s** | 117.3 kHz filter, signs at 250 kS/s. Less work for one narrow channel. |
| **Receive** | 2-FSK, OOK, 4FSK, GMSK and LoRa read from the stream. |
| **Transmit** | Steady level only: FSK, GFSK, 4FSK and narrow FM in the ISM bands. |
| **No hardware changes** | MISO and BUSY are pins a normal driver already uses. |

[![One 4800 baud test packet from the SX1262: envelope, spectrum, frequency trace with bits, waterfall](docs/images/fsk-decode.png)](docs/results.md)

*Our own test packet at 433.92 MHz, recorded with an SX1262. The recording is in [`tests/data`](tests/data) and the tests read all four whole packets in it.*

[![What the signs keep of a signal's level: as they come, with the limiter undone, and a linear receiver](docs/images/level.png)](docs/iq.md#undoing-the-limiter)

*Simulated with [`research/one-bit/limiter.py`](research/one-bit/limiter.py).*

## How it works

[![BUSY is a 16 MHz clock, MISO is I while it is high and Q while it is low](docs/images/pins.svg)](docs/iq.md)

Writing `0xE4` to register `0x0587` turns BUSY into a 16 MHz clock and puts the sign of I and Q on MISO. The host samples both pins, votes, mixes and filters.

## State

| Item | State | Guide |
| --- | --- | --- |
| Sign I/Q on MISO and BUSY | Published by Jefferson Pimenta, used here on the air | [I/Q](docs/iq.md) |
| 125 kS/s and 31.25 kS/s decoders | Measured on the air | [Results](docs/results.md) |
| Undoing the limiter | Simulated, 9 dB seen on a test packet | [I/Q](docs/iq.md#undoing-the-limiter) |
| Pin table for `0x0587` | Measured | [Pins](docs/pins.md) |
| Endless FSK and FM sender | Measured on the air, read back with a HackRF | [Transmitting](docs/transmit.md) |
| Range, gain and filter codes | Measured on one board | [Range and gain](research/range-and-gain/README.md) |
| AM from signs | Simulated, poor: 8 dB SINAD at best | [One bit](research/one-bit/README.md) |
| AM from power readings | Simulated: 26 dB SINAD at 30 dB SNR | [One bit](research/one-bit/README.md) |
| Converter bits (`0x47`) | Published by Jefferson Pimenta, not tried here | [Pins](docs/pins.md) |
| Reception below 150 MHz | The chip's own 96 MHz line only, no outside signal | [Results](docs/results.md#not-proven) |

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
> Do not try unknown SPI commands on an SX126x. One of them could write memory that can only be written once.

## Credits and license

### sx1262-re by Jefferson Pimenta

[Jefferson Pimenta](https://github.com/jeffersonpimenta)'s MIT-licensed [sx1262-re](https://github.com/jeffersonpimenta/sx1262-re) is where the SX1262's I/Q comes from. These parts are from that project:

- Register `0x0587` with the sign I/Q (`0x44`) and the converter bits (`0x47`)
- The sign rate for each filter width
- Fast power readings from `0x08BE`, gain control at `0x089F`, retuning in receive through `0x088B` to `0x088E`

The [project notes](https://github.com/jeffersonpimenta/sx1262-re/blob/master/docs/STATE.md) go much further into the chip. The code here is our own.

### sx1262-adsb by antirez

[Salvatore Sanfilippo](https://github.com/antirez)'s MIT-licensed [sx1262-adsb](https://github.com/antirez/sx1262-adsb) receives aircraft at 1090 MHz with an SX1262 by reading its power every 0.75 µs from inside the chip. None of its code is included.

### Also

Register names in the tables are from [RadioLib](https://github.com/jgromes/RadioLib) where it has one.

Developed for [LakeShark](https://github.com/SAMS0N1TE/LakeShark). Our LR2021 work is in [lr2021-sdr](https://github.com/SAMS0N1TE/lr2021-sdr).

Licensed under the [MIT License](LICENSE), with the upstream copyright lines in [NOTICE.md](NOTICE.md).
