# Registers

[Guides](README.md) / Registers

**Undocumented registers we use or measured, with the source of each.**

| Register | What it does | Source |
| --- | --- | --- |
| `0x0581` | Bit 0 forces BUSY high | Ours |
| `0x0587` | Pin multiplexer for MISO, BUSY and DIO1 | [sx1262-re](https://github.com/jeffersonpimenta/sx1262-re), all 16 values [measured by us](pins.md) |
| `0x06A4` to `0x06A6` | FSK deviation, 24 bits, 32 MHz / 2^25 per step. Writable during a packet | Ours |
| `0x06BB` | Packet length in bytes. Writable during a packet | Name from RadioLib (`RX_TX_PLD_LEN`), use is ours |
| `0x088B` to `0x088E` | Carrier frequency. Writable during receive | sx1262-re; sweep timing [ours](results.md#sweep) |
| `0x089F` | AGC control. Writing `0`, then `7` recovers an FSK receiver that has lost sensitivity | sx1262-re |
| `0x08AC` | Receive gain. `0x94` and `0x96` are in the datasheet, `0x97` is 0.4 dB better | sx1262-re; `0x94` against `0x96` [measured by us](../research/range-and-gain/README.md#gain) |
| `0x08BE` | Instantaneous RSSI, about 110,000 readings/s | sx1262-re |
| `0x08DD` | Band divider | sx1262-re |

sx1262-re also covers output power (`0x0883`) and its risks. Read that section before writing the register.

## Filter codes

`SetModulationParams` accepts three bandwidth codes missing from the datasheet, measured here at -6 dB.

| Code | Width |
| --- | --- |
| `0x18` | 590 kHz |
| `0x10` | 720 kHz |
| `0x08` | 910 kHz |

> [!WARNING]
> These are registers, written with `WriteRegister`. Do not try unknown SPI commands: some of them may program one-time memory.

Next: [Pins](pins.md) · [Transmitting](transmit.md)
