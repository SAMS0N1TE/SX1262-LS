# Range, gain and filters

[Guides](../../docs/README.md) / Range and gain

**The synthesizer locks from 37 to 1447 MHz and from 2624 to 3494 MHz. Direct reception is strong from 360 to 1080 MHz.**

Measured on one LilyGO T-Display-P4 with its internal antenna. The markers are harmonics of the board's 40 MHz clock, which show where the receiver responds but give no sensitivity figure. The full tables and method are in [lr2021-sdr](https://github.com/SAMS0N1TE/lr2021-sdr/blob/main/research/sx1262-range/README.md).

## Lock

| Frequency | Calibration | Receive |
| --- | --- | --- |
| 25 to 36 MHz | Fails | No lock |
| 37 to 39 MHz | Fails | Locks |
| 40 to 113 MHz | Image error | Locks |
| 114 to 1440 MHz | Clean | Locks |
| 1441 to 1447 MHz | Fails | Locks at most points |
| 1448 to 2622 MHz | Fails | No lock |
| 2624 to 3494 MHz | Clean from 2630 to 3490 MHz | Locks |

The chip accepts any frequency without reporting an error, so PLL lock has to be checked with `GetDeviceErrors` and the status byte.

## Reception

| Marker | Above the noise floor |
| --- | --- |
| Below 340 MHz | 2 to 19 dB, with a stronger response 135 to 335 kHz away |
| 360 to 1080 MHz | 17 to 42 dB |
| 1120 to 1400 MHz | 0 to 14 dB, uneven |
| 2640 to 3200 MHz | 18 to 37 dB |

The offset response moves with the filter setting because it is the receiver's intermediate frequency.

## Gain

| Marker | Floor, `0x08AC = 0x94` | Floor, `0x96` |
| --- | --- | --- |
| 600 MHz | -112.2 dBm | -111.5 dBm |
| 920 MHz | -110.8 dBm | -110.8 dBm |
| 1120 MHz | -122.0 dBm | -123.7 dBm |
| 1400 MHz | -122.3 dBm | -124.2 dBm |

In band, board noise dominates the receiver noise, so boosted gain makes no difference there.

## Filters

Codes `0x18`, `0x10` and `0x08` are not in the datasheet and measured 590, 720 and 910 kHz at 6 dB down. The widest documented one, `0x09` (467 kHz), measured 420 kHz the same way.

## Limits

- One board, one antenna, one temperature.
- RSSI has 0.5 dB resolution and bottoms out at -127.5 dBm.
