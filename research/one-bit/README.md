# One bit, simulated

[Guides](../../docs/README.md) / One bit

**One-bit quantization costs FSK 1 to 2 dB and makes AM close to unusable.**

These scripts compare hard-limited I/Q from the SX1262 with a linear receiver behind the same channel filter. They only need numpy.

```bash
python level_and_am.py
python fsk_ais_rssi.py    # about a minute
python limiter.py
```

## Results

AIS, 9600 baud GMSK, bit errors:

| SNR | Linear | One-bit, 58.6 kHz filter | 117 kHz | 467 kHz |
| --- | --- | --- | --- | --- |
| 8 dB | 4.88 % | 6.13 % | 5.90 % | 6.48 % |
| 10 dB | 2.18 % | 2.83 % | 3.28 % | 3.49 % |
| 12 dB | 1.13 % | 1.18 % | 1.93 % | 1.97 % |
| 14 dB | 0.34 % | 0.47 % | 0.94 % | 0.76 % |

POCSAG at 1200 baud is error-free at 8 dB SNR with every filter.

Two AIS transmitters on the two channels at once, 117 kHz filter:

| Second signal | Bit errors, linear | Bit errors, one-bit | Stronger signal, one-bit |
| --- | --- | --- | --- |
| Equal level | 0 % | 19.87 % | 20.09 % |
| 3 dB weaker | 0 % | 36.84 % | 1.51 % |
| 6 dB weaker | 0 % | 40.84 % | 0 % |
| 20 dB weaker | 0 % | 20.58 % | 0 % |

AM, 1 kHz tone at 60 %, audio SINAD:

| SNR | Linear | One-bit, 117 kHz | One-bit, 467 kHz | RSSI, 0.5 dB steps |
| --- | --- | --- | --- | --- |
| 10 dB | 5.1 dB | 2.5 dB | 3.3 dB | 6.7 dB |
| 20 dB | 15.1 dB | 1.2 dB | 8.0 dB | 16.7 dB |
| 30 dB | 25.3 dB | -4.7 dB | 2.4 dB | 26.0 dB |
| 40 dB | 35.1 dB | -8.3 dB | -0.6 dB | 32.9 dB |

The RSSI column samples `0x08BE` at 32 kS/s behind the 9.7 kHz filter, which is the better route to AM on this chip. It has not been implemented.

Recovered level in a 12.5 kHz channel behind the 467 kHz filter, without amplitude recovery:

| True | 0 dB | 5 dB | 10 dB | 15 dB | 20 dB | 30 dB | 40 dB |
| --- | --- | --- | --- | --- | --- | --- | --- |
| One-bit | 0.0 | 2.7 | 6.4 | 10.0 | 12.3 | 13.2 | 13.3 |

`limiter.py` generates the table and plot in [Raw I/Q](../../docs/iq.md#undoing-the-limiter).

## Limits

- White noise and ideal filters, with only an approximation of the chip's filter shape.
- No fading or clock error, one run per point.
