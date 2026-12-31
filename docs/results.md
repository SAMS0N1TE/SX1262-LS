# Results

[Guides](README.md) / Results

**Everything here was received with one SX1262 on a LilyGO T-Display-P4. Signals are our own test signals unless a row says so.**

The protocol decoders are in [LakeShark](https://github.com/SAMS0N1TE/LakeShark). This repo has the I/Q path and the 2-FSK bit reader.

## Stream

| Test | Result |
| --- | --- |
| 125 kS/s over Wi-Fi, 16 s | 0 lost pairs |
| LoRa SF12 packet, dechirped from the stream | 49 dB over the median, noise 11 dB |

## Received from I/Q

| Signal | Result |
| --- | --- |
| 2-FSK, 4,800 baud | 2 of 2, clock read as 4,801 |
| 2-FSK from a CC1101 off the air, 2,400 baud | Rate right in 17 of 17 captures |
| OOK, 350 µs pulses | 3 of 3 |
| EV1527 remote | Code read |
| POCSAG | 9 of 9 pages, 0 errors |
| FLEX, all four speeds | 8 of 8 pages, 0 errors |
| APRS on 433.92 MHz | Position read |
| AIS on 433.92 MHz | Our test ship heard |
| SAME | 2 of 2 |
| RS41 frames | 12, 0 bad |
| DFM17 frames | 72 of 72 |
| Wireless M-Bus S and T | 59 each, 0 rejected |
| Z-Wave R1 and R2 at once | Both read |
| ERT SCM on a fixed frequency | Read |
| POCSAG off the air, 1 minute | 9 frames, 3 pages, 28 codeword errors |
| P25 voice off the air | 193 voice frames, speech heard |

## Received with the chip's own modem

| Signal | Result |
| --- | --- |
| Wi-SUN 1b headers, 906.2 MHz | 57 of 57 |
| Wi-SUN 2a headers | 120, 0 errors |
| Wi-SUN 3 headers | 56, 1 error |
| LoRa, 32 channels in turn | 4 of 100 packets missed |
| LoRa, 2 channels in turn | 7 of 40 packets missed |
| FLRC as plain 260 kbit/s FSK | 1,600 of 1,600 each way with an LR2021 ([details](https://github.com/SAMS0N1TE/lr2021-sdr/blob/main/research/flrc-over-fsk/README.md)) |

## Sweep

64 bins over 4 MHz at 915 and 434 MHz, 300 µs to settle.

| | Through standby | Writing `0x088B` in receive |
| --- | --- | --- |
| Time per bin | 1140 µs | 900 µs |
| Steady carrier | | 14 to 18 dB more |

Steps of 125 kHz and narrower need twice the settling time. Without it they read 10 dB low and leak into the next bin.

## Not proven

- **Range.** All our own signals came from close by. We have no sensitivity figure for the I/Q path.
- **Below 150 MHz.** The I/Q path runs at 96 MHz and shows the chip's own line there, 33 dB up. No outside signal was shown.
- **Real FLEX pagers, weather balloons, gas or water meters.** Only our own copies of their signals.
- **Hopping meters.** Listening on one channel catches a hopping burst only now and then.

Next: [Raw I/Q](iq.md) · [Range and gain](../research/range-and-gain/README.md)
