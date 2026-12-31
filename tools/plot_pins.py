"""Draws docs/images/pins.svg: what BUSY and MISO do, and the way to complex samples."""
from pathlib import Path

W, H = 920, 400
INK, MUTED, BLUE, ORANGE = "#0b0b0b", "#52514e", "#2a78d6", "#eb6834"
out = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}" font-family="Segoe UI, Arial, sans-serif">',
       f'<rect width="{W}" height="{H}" fill="#fcfcfb"/>']


def text(x, y, s, size=13, colour=MUTED, weight=400, anchor="start"):
    out.append(f'<text x="{x}" y="{y}" font-size="{size}" font-weight="{weight}" text-anchor="{anchor}" fill="{colour}">{s}</text>')


text(30, 34, "0x0587 = 0xE4: I and Q sign bits on two SPI pins", 19, INK, 600)
text(30, 56, "BUSY is a 16 MHz clock. MISO carries I on the high phase and Q on the low phase.")
left, half, high = 110, 46, 34
signs = [(1, 0)] * 3 + [(0, 0)] * 3 + [(0, 1)] * 2      # a few clocks of three pairs
for name, y in (("BUSY", 92), ("MISO", 152)):
    text(30, y + 23, name, 14, INK, 600)
clock, x = [f"M{left} {92 + high}"], left
for i, q in signs:
    clock.append(f"V92 H{x + half} V{92 + high} H{x + 2 * half}")
    for k, (level, letter, colour) in enumerate(((i, "I", BLUE), (q, "Q", ORANGE))):
        at = x + k * half
        out.append(f'<rect x="{at}" y="152" width="{half}" height="{high}" fill="{colour}" fill-opacity="{.85 if level else .16}" stroke="#fcfcfb"/>')
        text(at + half / 2, 174, f"{letter} {'+' if level else '-'}", 13, "#fff" if level else INK, 600, "middle")
    x += 2 * half
out.append(f'<path d="{" ".join(clock)}" fill="none" stroke="{INK}" stroke-width="2"/>')
text(left, 208, "Solid = positive sign. I/Q updates every 1 us (467 kHz filter) or 4 us (117 kHz). Clock not to scale.", 12)
steps = (("Sample", "both pins", "10 MS/s"), ("Majority vote", "20 samples per pair", "500 kS/s"), ("Mix", "62.5 kHz offset", "500 kS/s"),
         ("Filter", "64-tap FIR, /4", "125 kS/s"), ("Recover level", "in-band power ratio", "125 kS/s"))
wide, gap = 152, 25
for n, (a, b, c) in enumerate(steps):
    x = 30 + n * (wide + gap)
    out.append(f'<rect x="{x}" y="252" width="{wide}" height="104" rx="4" fill="#fff" stroke="#c9c8c0"/>')
    out.append(f'<rect x="{x}" y="252" width="{wide}" height="5" rx="2" fill="{ORANGE if n == 4 else BLUE}"/>')
    text(x + 14, 284, a, 16, INK, 600)
    text(x + 14, 307, b, 13)
    text(x + 14, 340, c, 14, INK, 600)
    if n:
        out.append(f'<path d="M{x - gap + 4} 304 H{x - 6} m-6 -5 l6 5 l-6 5" fill="none" stroke="{MUTED}" stroke-width="1.6"/>')
text(30, 380, "The wide path, src/sx1262_wide.c. Input is 2.5 MB/s, output 16-bit I/Q.", 12)
out.append("</svg>")
path = Path(__file__).resolve().parents[1] / "docs/images/pins.svg"
path.write_text("\n".join(out) + "\n", encoding="utf-8", newline="\n")
print(path)
