"""Plot one packet of tests/data/fsk_433.iq16 and the bits in it.

usage: python plot_fsk_decode.py [capture.iq16] [out.png]   (needs matplotlib)
"""
import sys
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
from matplotlib.colors import LinearSegmentedColormap

ROOT = Path(__file__).resolve().parents[1]
src = sys.argv[1] if len(sys.argv) > 1 else ROOT / "tests/data/fsk_433.iq16"
out = sys.argv[2] if len(sys.argv) > 2 else ROOT / "docs/images/fsk-decode.png"
fs, baud, sync = 125000.0, 4800.0, "00101101110101000100110001010011"

v = np.fromfile(src, "<i2").reshape(-1, 2).astype(float)
x, spb = v[:, 0] + 1j * v[:, 1], fs / baud
t_ms = np.arange(len(x)) / fs * 1e3
disc = np.angle(x[1:] * np.conj(x[:-1])) * fs / (2 * np.pi)
disc = np.concatenate([[0], np.convolve(disc, np.ones(19) / 19, "same")])
power = np.convolve(abs(x) ** 2, np.ones(125) / 125, "same")
on = power > np.sqrt(np.percentile(power, 5) * np.percentile(power, 95))
edges = np.flatnonzero(np.diff(on.astype(int)))
a, b = next((p, q) for p, q in zip(edges, edges[1:]) if on[p + 1] and p > 0)       # the first whole packet
lo, hi = np.percentile(disc[a + 200:b - 200], [10, 90])
centre = (lo + hi) / 2

# The bit phase with the widest eye, then the sync word.
phase = max(np.arange(0, spb, .5), key=lambda p: np.mean(abs(disc[np.arange(a + 60 + p, b - 40, spb).astype(int)] - centre)))
at = np.arange(a + 60 + phase, b, spb)
bits = "".join("1" if disc[int(k)] > centre else "0" for k in at)
k = bits.find(sync)
if k < 0:
    sys.exit("sync 2DD44C53 not found")
data = "%0*X" % (16, int(bits[k + 32:k + 96], 2))
fields = [("PREAMBLE  AA", (a - at[0]) / spb + .5, k), ("SYNC  2DD4 4C53", k, k + 32), ("DATA  " + " ".join(data[i:i + 4] for i in range(0, 16, 4)), k + 32, k + 96)]

bg, ink, muted, accent, violet = "#ffffff", "#152238", "#52647a", "#087f8c", "#9a4e9f"
cmap = LinearSegmentedColormap.from_list("radio", ["#070d19", "#221842", "#69388f", "#dc507b", "#ffaf66", "#fff5c3"])
plt.rcParams.update({"font.family": "DejaVu Sans", "font.size": 11, "text.color": ink, "axes.labelcolor": muted,
                     "xtick.color": muted, "ytick.color": muted, "axes.edgecolor": "#cbd5e1", "savefig.facecolor": bg})
fig = plt.figure(figsize=(16, 12), facecolor=bg)
gs = fig.add_gridspec(3, 2, height_ratios=[1, 1.25, 1], left=.075, right=.9, top=.785, bottom=.07, hspace=.55, wspace=.22)


def style(ax, title):
    ax.set_facecolor(bg)
    for s in ("top", "right"):
        ax.spines[s].set_visible(False)
    ax.grid(color="#cbd5e1", alpha=.4, lw=.6)
    ax.set_title(title, loc="left", fontsize=12, weight="bold", pad=14)


fig.text(.075, .95, "SX1262-LS  /  PACKET DECODE", color=accent, fontsize=12, weight="bold")
fig.text(.075, .885, "2-FSK from one-bit I/Q", fontsize=34, weight="bold")
fig.text(.075, .842, f"{baud:.0f} baud  |  {(hi - lo) / 1e3:.1f} kHz tone spacing  |  test packet, all bytes decoded", color=muted, fontsize=13)
fig.text(.90, .95, "433.92 MHz", ha="right", fontsize=17, weight="bold")
fig.text(.90, .91, f"{fs / 1e3:.0f} ksample/s  |  {len(x) / fs * 1e3:.0f} ms captured", ha="right", color=muted, fontsize=12)

e = fig.add_subplot(gs[0, 0])
style(e, "01  SIGNAL ENVELOPE")
db = 10 * np.log10(power + 1)
db -= np.median(db[~on])
e.plot(t_ms, db, color=accent, lw=1.1)
e.fill_between(t_ms, db.min(), db, color=accent, alpha=.10)
e.axvspan(a / fs * 1e3, b / fs * 1e3, color=violet, alpha=.10)
e.set(xlim=(0, t_ms[-1]), ylim=(db.min(), None), xlabel="Time into recording (ms)", ylabel="Power over noise (dB)")

s = fig.add_subplot(gs[0, 1])
style(s, "02  PACKET SPECTRUM")
n = 1 << int(np.ceil(np.log2(b - a)))
p = np.fft.fftshift(abs(np.fft.fft(x[a:b] * np.hanning(b - a), n)) ** 2)
f = (np.fft.fftshift(np.fft.fftfreq(n, 1 / fs)) - centre) / 1e3
p = np.convolve(10 * np.log10(p / p.max() + 1e-12), np.ones(9) / 9, "same")
s.plot(f, p, color=accent, lw=1.2)
s.fill_between(f, -60, p, color=accent, alpha=.10)
s.set(xlim=(-30, 30), ylim=(-60, 3), xlabel="Offset from centre (kHz)", ylabel="Relative power (dB)")

d = fig.add_subplot(gs[1, :])
style(d, "03  FREQUENCY TRACE AND DECODED BITS")
l, r = max(0, a - 200), b + 200
d.plot(t_ms[l:r], (disc[l:r] - centre) / 1e3, color=accent, lw=1.0)
d.axhline(0, color="#cbd5e1", lw=.8)
d.set(xlim=(t_ms[l], t_ms[r]), ylim=(-11, 17), xlabel="Time into recording (ms)", ylabel="Frequency (kHz)")
for (name, i0, i1), shade in zip(fields, ("#e7f2f3", "#f1e6f2", "#e7f2f3")):
    t0, t1 = ((at[0] + (i - .5) * spb) / fs * 1e3 for i in (i0, i1))
    d.axvspan(t0, t1, ymin=0, ymax=.72, color=shade, zorder=0)
    d.text((t0 + t1) / 2, 12.5, name, ha="center", fontsize=10.5, weight="bold", color=violet if "SYNC" in name else accent)
for i in range(k, k + 96):
    d.text(at[i] / fs * 1e3, -9.3, bits[i], ha="center", fontsize=9, family="DejaVu Sans Mono")

w = fig.add_subplot(gs[2, :])
style(w, "04  WATERFALL")
nf, hop = 128, 8
rows = np.array([np.fft.fftshift(abs(np.fft.fft(x[i:i + nf] * np.hanning(nf))) ** 2) for i in range(l, r - nf, hop)])
ff = (np.fft.fftshift(np.fft.fftfreq(nf, 1 / fs)) - centre) / 1e3
im = w.pcolormesh((l + np.arange(len(rows)) * hop + nf / 2) / fs * 1e3, ff, 10 * np.log10(rows / rows.max() + 1e-12).T,
                  shading="nearest", cmap=cmap, vmin=-55, vmax=0, rasterized=True)
w.set(xlim=(t_ms[l], t_ms[r]), ylim=(-30, 30), xlabel="Time into recording (ms)", ylabel="Offset (kHz)")
w.grid(False)
cb = fig.colorbar(im, cax=fig.add_axes([.915, .07, .012, .19]), ticks=[-50, -25, 0])
cb.set_label("Relative power (dB)")
fig.text(.075, .025, "ONE-BIT I/Q  /  AMPLITUDE RECOVERY  /  QUADRATURE DISCRIMINATOR", color=accent, fontsize=10)
fig.text(.90, .025, "Level relative to noise", ha="right", color=muted, fontsize=10)
fig.savefig(out, dpi=120)
print(bits[k:k + 96], data, "->", out)
