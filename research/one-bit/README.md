# One bit, simulated

[Guides](../../docs/README.md) / One bit

**Signs cost FSK 1 to 2 dB. They cost AM nearly everything.**

The SX1262 gives one bit for I and one for Q. These scripts compare that with a linear receiver behind the same filter. They need numpy only.

```bash
python level_and_am.py
python fsk_ais_rssi.py    # about a minute
python limiter.py
```

## Results

AIS, 9600 baud GMSK, bit errors:

| SNR | Linear | Signs, 58.6 kHz filter | 117 kHz | 467 kHz |
| --- | --- | --- | --- | --- |
| 8 dB | 4.88 % | 6.13 % | 5.90 % | 6.48 % |
| 10 dB | 2.18 % | 2.83 % | 3.28 % | 3.49 % |
| 12 dB | 1.13 % | 1.18 % | 1.93 % | 1.97 % |
| 14 dB | 0.34 % | 0.47 % | 0.94 % | 0.76 % |

POCSAG at 1200 baud has no errors left at 8 dB with any filter.

Two AIS ships at once on the two channels, 117 kHz filter:

| Second ship | Its bit errors, linear | Signs | Stronger ship, signs |
| --- | --- | --- | --- |
| As strong | 0 % | 19.87 % | 20.09 % |
| 3 dB weaker | 0 % | 36.84 % | 1.51 % |
| 6 dB weaker | 0 % | 40.84 % | 0 % |
| 20 dB weaker | 0 % | 20.58 % | 0 % |

AM, 1 kHz tone at 60 %, audio SINAD:

| SNR | Linear | Signs, 117 kHz | Signs, 467 kHz | Power readings, 0.5 dB steps |
| --- | --- | --- | --- | --- |
| 10 dB | 5.1 dB | 2.5 dB | 3.3 dB | 6.7 dB |
| 20 dB | 15.1 dB | 1.2 dB | 8.0 dB | 16.7 dB |
| 30 dB | 25.3 dB | -4.7 dB | 2.4 dB | 26.0 dB |
| 40 dB | 35.1 dB | -8.3 dB | -0.6 dB | 32.9 dB |

The power readings are `0x08BE` at 32,000 a second behind the 9.7 kHz filter, so AM should go that way. We have not built it.

Level in a 12.5 kHz channel behind the 467 kHz filter:

| True | 0 dB | 5 dB | 10 dB | 15 dB | 20 dB | 30 dB | 40 dB |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Signs | 0.0 | 2.7 | 6.4 | 10.0 | 12.3 | 13.2 | 13.3 |

`limiter.py` makes the table and the picture in [Raw I/Q](../../docs/iq.md#undoing-the-limiter).

## Limits

- White noise and ideal filters. The chip's own filter shape is only approximated.
- No fading, no clock error, one run per point.
