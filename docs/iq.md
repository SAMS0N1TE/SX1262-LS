# Raw I/Q

[Guides](README.md) / Raw I/Q

**With `0x0587 = 0xE4` the SX1262 puts the sign of I and Q on MISO and a 16 MHz clock on BUSY.**

![BUSY is a 16 MHz clock, MISO is I while it is high and Q while it is low](images/pins.svg)

Found by [Jefferson Pimenta](https://github.com/jeffersonpimenta/sx1262-re), who writes `0x44`. We keep bit 7 set as well, see [Pins](pins.md).

| | Wide | Narrow |
| --- | --- | --- |
| Channel filter | 467 kHz | 117.3 kHz |
| Signs | 1 MS/s | 250 kS/s |
| Pin samples | 10 MS/s | 5 MS/s |
| Tuned below the channel by | 62.5 kHz | 15.625 kHz |
| Decimation | 64-tap FIR | Third-order CIC |
| Output | 125 kS/s | 31.25 kS/s |
| Code | [`sx1262_wide.c`](../src/sx1262_wide.c) | [`sx1262_narrow.c`](../src/sx1262_narrow.c) |

## Why the offset

A limiter makes harmonics. With the chip tuned a sixteenth of the sign rate beside the channel, they miss its middle. The mixer takes the offset out again.

## Undoing the limiter

The signs have the same power whatever comes in. What changes is how much of it lands in the channel: a quarter for noise alone, all of it for a clean signal. That share gives the SNR, and the SNR gives the level.

| Carrier over the noise in 467 kHz | Linear | Signs | Limiter undone |
| --- | --- | --- | --- |
| -15 dB | -16.7 dB | -17.7 dB | -17.5 dB |
| -6 dB | -7.6 dB | -9.1 dB | -8.3 dB |
| 0 dB | -1.5 dB | -4.5 dB | -1.3 dB |
| 6 dB | 4.5 dB | -2.1 dB | 6.6 dB |
| 12 dB | 10.5 dB | -1.6 dB | 11.0 dB |
| 18 dB | 16.5 dB | -1.5 dB | 12.3 dB |
| 27 dB | 25.5 dB | -1.5 dB | 12.2 dB |

Simulated with [`limiter.py`](../research/one-bit/limiter.py), height of the carrier's line. The channel is about a quarter of the filter, so 12 dB here is 18 dB in the channel. On a test packet we saw 9 dB of level come back.

The gain glides over a quarter of a millisecond. When it followed every 64 µs it put a skirt round strong carriers, 11.2 dB over the noise further out in the simulation and 3.5 dB with the glide.

## Limits

- **Level is relative to the noise.** There is no dBm.
- **A strong neighbour takes over.** Within about 233 kHz of the tuning it owns the limiter and the whole channel drops.
- **When it leaves, the noise comes back.** A trigger that follows the noise fired about once a second at 915.1 MHz. Held at the known noise power it fired 0 times in 34 s.
- **Two signals at once:** the weaker one is lost unless it is close to the other in strength.
- **On/off keying near the tuning:** a carrier within about 200 Hz of it swings between two strengths.
- **Strong pulses swing inside** by up to 12 dB. Set the slicer near the noise.
- **Power readings and I/Q do not work together.** SPI is off while the pins stream.

Next: [Results](results.md) · [One bit, simulated](../research/one-bit/README.md)
