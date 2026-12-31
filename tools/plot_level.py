"""Draws docs/images/level.png from research/one-bit/limiter.py   (needs matplotlib)"""
import sys
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "research/one-bit"))
from limiter import run  # noqa: E402

snr = list(range(-15, 28, 3))
linear, signs, rebuilt = zip(*(run(s) for s in snr))
plt.rcParams.update({"font.family": "DejaVu Sans", "font.size": 13})
fig, ax = plt.subplots(figsize=(12, 5.6), facecolor="#f5f7fa")
ax.set_facecolor("#f5f7fa")
ax.grid(color="#e2e6ec")
for s in ("top", "right"):
    ax.spines[s].set_visible(False)
for y, colour, name, width in ((linear, "#94a3b8", "linear receiver", 2), (rebuilt, "#0f7fa8", "signs, limiter undone", 3), (signs, "#dd7a26", "signs as they come", 3)):
    ax.plot(snr, y, "o-", color=colour, lw=width, ms=6)
    ax.text(27.6, y[-1], name, color=colour if colour != "#94a3b8" else "#64748b", va="center", weight="bold")
ax.set(xlim=(-15.5, 27), xticks=range(-15, 28, 6), xlabel="Carrier over the noise in the 467 kHz filter (dB)", ylabel="Height of its line (dB)")
fig.text(.075, .935, "What the signs keep of a signal's level", fontsize=18, weight="bold")
fig.text(.075, .885, "Simulated carrier 5 kHz off the middle, 125 kS/s, 512-point FFT", color="#475569")
fig.subplots_adjust(left=.075, right=.78, top=.84, bottom=.125)
fig.savefig(ROOT / "docs/images/level.png", dpi=130, facecolor=fig.get_facecolor())
