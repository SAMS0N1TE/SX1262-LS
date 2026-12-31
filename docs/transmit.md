# Transmitting

[Guides](README.md) / Transmitting

**The SX1262 works as a continuous FSK/FM transmitter when its deviation register is rewritten during a packet.**

Transmit in the ISM bands and within local limits. All of our tests did.

## Method

With a payload of all ones, the FSK modem holds the carrier at the center frequency plus the deviation. Registers `0x06A4` to `0x06A6` hold that deviation and take effect immediately, so writing them modulates the carrier directly. Writing the carrier frequency registers instead makes the PLL relock.

| Setting | Value |
| --- | --- |
| Center frequency | 62.5 kHz below the wanted carrier |
| Bitrate | 100 kbit/s, no shaping |
| Deviation | 62.5 kHz, which is 65536 steps |
| Packet | 255 bytes, buffer filled with `0xFF` |
| Update rate | 50,000 values/s, 2 Hz resolution, up to ±60 kHz |

1. `sx_freq_from_iq8` converts 8-bit I/Q to deviation values and rejects signals without a constant envelope.
2. Configure the chip as in the table and start the packet.
3. Write the 6 bytes from `sx_freq_write` from a timer interrupt.
4. Every 64 values, write the 4 bytes from `sx_freq_keep`, which holds the end of the packet 64 bytes ahead of the transmitter.
5. Switch to standby to stop.

Skip the BUSY wait between these writes. The register sequences are in [`sx1262_freq.c`](../src/sx1262_freq.c), and the timer interrupt is platform specific.

## Measured

| | |
| --- | --- |
| **Longest transmission** | 892 ms without interruption |
| **Write rate** | About 17,000/s, one every 58 µs, using 4 % of one ESP32-P4 core |
| **Modulation bandwidth** | Flat to 1 kHz, -1.4 dB at 2.8 kHz, -3 dB at 4 kHz, -6 dB at 5.8 kHz |

This covers voice FM and FSK up to about 4800 baud.

| Replayed recording | Correlation with the original |
| --- | --- |
| APRS, 496 ms | 0.94 |
| 2-FSK packets | 0.93, all bytes decoded with a HackRF |
| RS41 | 0.85 |

## Limits

- Constant envelope only, which excludes AM, OOK and QPSK. LoRa is not supported either.
- Writing `0x06BB` extends the packet, not its data. On an SX1262 in a Station G2, a 255-byte packet extended this way sent its 255 bytes correctly and then repeated the last one up to the end of the packet, although the buffer had been refilled. The all-ones payload used here hides this. ([Measurement](https://github.com/cfbird/opv-g2/blob/main/docs/sx1262.md#a-packet-without-an-end-why-it-works-for-them-and-not-for-us))
- Some updates closer together than 40 µs are dropped.
- Replays have only been verified with a HackRF, not with a commercial receiver.

Next: [Registers](registers.md) · [Results](results.md)
