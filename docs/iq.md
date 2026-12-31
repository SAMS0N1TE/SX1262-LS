# Raw I/Q

[Guides](README.md) / Raw I/Q

**With `0x0587 = 0xE4` the SX1262 outputs the sign bits of I and Q on MISO, multiplexed by a 16 MHz clock on BUSY.**

![BUSY is a 16 MHz clock, MISO carries I on the high phase and Q on the low phase](images/pins.svg)

[Jefferson Pimenta](https://github.com/jeffersonpimenta/sx1262-re) documented this output with the value `0x44`. We also keep bit 7 set, for the reasons in [Pins](pins.md).

| | Wide | Narrow |
| --- | --- | --- |
| Channel filter | 467 kHz | 117.3 kHz |
| Sign-bit rate | 1 MS/s | 250 kS/s |
| Pin sample rate | 10 MS/s | 5 MS/s |
| Tuning offset below the channel | 62.5 kHz | 15.625 kHz |
| Decimation | 64-tap FIR | Third-order CIC |
| Output | 125 kS/s | 31.25 kS/s |
| Code | [`sx1262_wide.c`](../src/sx1262_wide.c) | [`sx1262_narrow.c`](../src/sx1262_narrow.c) |

## Tuning offset

Hard limiting generates odd harmonics of whatever sits off center. Tuning one sixteenth of the sign-bit rate below the channel keeps those products away from the channel center, and the digital mixer then shifts the signal back to zero.

## Undoing the limiter

A hard-limited signal has constant total power, so amplitude survives only in how that power is distributed. Noise alone puts about a quarter of it inside the channel and a clean carrier puts nearly all of it there. The decoder converts that ratio to an SNR estimate and scales the I/Q output to match.

| SNR in 467 kHz | Linear receiver | Sign bits | With recovery |
| --- | --- | --- | --- |
| -15 dB | -16.7 dB | -17.7 dB | -17.5 dB |
| -6 dB | -7.6 dB | -9.1 dB | -8.3 dB |
| 0 dB | -1.5 dB | -4.5 dB | -1.3 dB |
| 6 dB | 4.5 dB | -2.1 dB | 6.6 dB |
| 12 dB | 10.5 dB | -1.6 dB | 11.0 dB |
| 18 dB | 16.5 dB | -1.5 dB | 12.3 dB |
| 27 dB | 25.5 dB | -1.5 dB | 12.2 dB |

The table gives the height of the carrier in the spectrum, simulated with [`limiter.py`](../research/one-bit/limiter.py). The channel is about a quarter of the filter bandwidth, so 12 dB SNR here is 18 dB in the channel. On a recorded test packet, recovery restored 9 dB of dynamic range.

Gain is interpolated over about 250 µs. Updating it in 64 µs steps modulated strong carriers and raised sidebands 11.2 dB above the far-out noise floor in simulation, compared with 3.5 dB when interpolated.

## Limits

- **No absolute level.** Amplitude is relative to the noise floor, with no dBm calibration.
- **Capture effect.** A stronger signal within about 233 kHz of the tuned frequency captures the limiter and suppresses the whole channel.
- **Noise-tracking triggers misfire.** The noise floor returns when a strong signal drops, so an adaptive squelch at 915.1 MHz triggered about once a second. A squelch fixed at the known noise power did not trigger in 34 s.
- **Co-channel signals.** With two simultaneous signals, the weaker one is lost unless the two are close in level.
- **OOK near the tuned frequency.** A carrier within about 200 Hz of it alternates between two amplitudes.
- **Amplitude ripple on strong pulses** reaches 12 dB, so the slicer threshold belongs close to the noise floor.
- **RSSI is unavailable while streaming,** because the I/Q output takes over the SPI pins.

Next: [Results](results.md) · [One bit, simulated](../research/one-bit/README.md)
