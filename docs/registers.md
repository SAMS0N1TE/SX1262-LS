# Registers

[Guides](README.md) / Registers

**Registers outside the datasheet that we use or measured, and who published them.**

| Register | What it does | Source |
| --- | --- | --- |
| `0x0581` | Bit 0 holds BUSY high | Ours |
| `0x0587` | What MISO, BUSY and DIO1 carry | [sx1262-re](https://github.com/jeffersonpimenta/sx1262-re), all 16 values [measured by us](pins.md) |
| `0x06A4` to `0x06A6` | FSK deviation, 24 bits, one step is 32 MHz / 2^25. Can change during a packet | Ours |
| `0x06BB` | Byte count the packet ends on. Can change during a packet | Name from RadioLib (`RX_TX_PLD_LEN`), use is ours |
| `0x088B` to `0x088E` | Carrier frequency. Can change during receive | sx1262-re; sweep timing [ours](results.md#sweep) |
| `0x089F` | Gain control. `0`, then `7` cures an FSK receiver gone deaf | sx1262-re |
| `0x08AC` | Receive gain. `0x94` and `0x96` are in the datasheet, `0x97` is 0.4 dB better | sx1262-re; `0x94` against `0x96` [measured by us](../research/range-and-gain/README.md#gain) |
| `0x08BE` | Power reading, about 110,000 a second | sx1262-re |
| `0x08DD` | Band divider | sx1262-re |

sx1262-re also covers output power (`0x0883`) and says how it can go wrong. Read that before writing it.

## Filter codes

`SetModulationParams` takes three filter codes the datasheet does not list. Measured at 6 dB down.

| Code | Width |
| --- | --- |
| `0x18` | 590 kHz |
| `0x10` | 720 kHz |
| `0x08` | 910 kHz |

> [!WARNING]
> These are registers, written with `WriteRegister`. Do not try unknown SPI commands: one of them could write memory that can only be written once.

Next: [Pins](pins.md) · [Transmitting](transmit.md)
