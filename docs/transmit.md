# Transmitting

[Guides](README.md) / Transmitting

**The SX1262 sends any FSK or FM waveform of steady level by changing its deviation register during one endless packet.**

Use it in the ISM bands, within your local limits. We only sent there.

## How

The FSK modem sends nothing but ones, so the carrier sits at the frequency plus the deviation. Registers `0x06A4` to `0x06A6` hold the deviation, and the carrier follows them. Changing the carrier frequency itself makes the synthesizer lock again.

| Setting | Value |
| --- | --- |
| Carrier | 62.5 kHz below the wanted frequency |
| Bitrate | 100 kbit/s, no shaping |
| Deviation | 62.5 kHz, which is 65536 steps |
| Packet | 255 bytes, buffer full of `0xFF` |
| Values | 50,000 a second, 2 Hz each, up to 60 kHz either side |

1. `sx_freq_from_iq8` turns 8-bit I/Q into values. It refuses a signal whose level changes.
2. Set the chip up as in the table and start the packet.
3. On a timer, write the 6 bytes from `sx_freq_write`.
4. Every 64 values, write the 4 bytes from `sx_freq_keep`. The packet end stays 64 bytes away.
5. Go to standby to stop.

Do not wait for BUSY between the writes. The code is in [`sx1262_freq.c`](../src/sx1262_freq.c). The timer interrupt is left to you.

## Measured

| | |
| --- | --- |
| **Longest piece** | 892 ms, no break |
| **Writes** | About 17,000 a second, one every 58 µs, 4 % of one ESP32-P4 core |
| **Response** | Flat to 1 kHz, -1.4 dB at 2.8 kHz, -3 dB at 4 kHz, -6 dB at 5.8 kHz |

That is enough for voice FM and FSK up to about 4800 baud.

| Replayed recording | Match with the original |
| --- | --- |
| APRS, 496 ms | 0.94 |
| 2-FSK packets | 0.93, read back byte for byte with a HackRF |
| RS41 | 0.85 |

## Limits

- Steady level only. No AM, no OOK, no LoRa, no QPSK.
- Of changes closer together than 40 µs some are left out.
- No commercial receiver has decoded a replay yet. We only read them back with a HackRF.

Next: [Registers](registers.md) · [Results](results.md)
