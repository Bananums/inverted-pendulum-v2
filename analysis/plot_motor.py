"""Make the motor figures for the report, from the data in data/motor/.

The two measurements shown in the report are chosen by name below.

Usage: venv/bin/python analysis/plot_motor.py
"""

import math
from pathlib import Path

import matplotlib
matplotlib.use("svg")  # no screen needed
matplotlib.rcParams["svg.hashsalt"] = "motor"  # the same data gives the same file
import matplotlib.pyplot as plt
import numpy as np

from motor import DATA_FOLDER, analyse, load

FILES = ["steady-speed-2026-12-28-154452.csv", "steady-speed-2026-12-28-154551.csv"]
FIGURES = Path(__file__).resolve().parents[1] / "docs" / "figures"

BLUE, ORANGE, GRAY = "#257de0", "#f47230", "#8a8a8a"
TEXT, TEXT_LIGHT, GRID = "#191919", "#666666", "#e6e6e6"


def new_figure(xlabel, ylabel):
    figure, axes = plt.subplots(figsize=(7, 4), facecolor="white")
    axes.set_xlabel(xlabel, color=TEXT_LIGHT)
    axes.set_ylabel(ylabel, color=TEXT_LIGHT)
    axes.grid(color=GRID, linewidth=0.8)
    axes.set_axisbelow(True)
    axes.spines[:].set_visible(False)
    axes.tick_params(colors=TEXT_LIGHT, length=0)
    return figure, axes


def save(figure, axes, name):
    axes.legend(frameon=False, labelcolor=TEXT)
    figure.tight_layout()
    figure.savefig(FIGURES / name, metadata={"Date": None})
    print(f"Saved docs/figures/{name}")


runs = [load(DATA_FOLDER / name) for name in FILES]
analysed = [analyse(*run) for run in runs]
speeds, currents, generated = (np.concatenate([points[i] for points, _ in analysed]) for i in range(3))
measured = np.mean([result["torque_constant"] for _, result in analysed])
offset = np.mean([result["voltage_offset"] for _, result in analysed])
from_kv = float(runs[0][0]["torque_constant_in_use_nm_per_a"])

# Generated voltage against speed
figure, axes = new_figure("Speed (turns/s)", "Generated voltage (V)")
for direction in (-1, 1):
    line = np.array([0, 10.5]) * direction
    axes.plot(line, line * 2 * math.pi * from_kv / 1.5, color=GRAY, linewidth=2,
              label=f"From the KV rating, {from_kv:.4f} Nm/A" if direction > 0 else None)
    axes.plot(line, line * 2 * math.pi * measured / 1.5 + direction * offset, color=BLUE, linewidth=2,
              label=f"Fitted line, {measured:.4f} Nm/A" if direction > 0 else None)
axes.plot(speeds, generated, "o", color=BLUE, markersize=8, markeredgecolor="white",
          markeredgewidth=1.5, label="Measured")
save(figure, axes, "motor-voltage.svg")

# Friction against speed
figure, axes = new_figure("Speed (turns/s)", "Friction torque (mNm)")
# The second measurement is drawn as rings, so that points on top of each other are visible.
styles = [{"color": BLUE, "markersize": 8},
          {"color": ORANGE, "markersize": 13, "markerfacecolor": "none", "markeredgewidth": 2}]
for ((run_speeds, run_currents, _), _), style, label in zip(analysed, styles, ("First measurement", "Second measurement")):
    axes.plot(run_speeds, 1000 * measured * abs(run_currents), "o", label=label, **style)
axes.set_xlim(-11, 11)
axes.set_ylim(0, 5)
save(figure, axes, "motor-friction.svg")
friction = 1000 * measured * abs(currents)
print(f"Torque constant {measured:.5f} Nm/A, friction {friction.min():.2f} to {friction.max():.2f} mNm, average {friction.mean():.2f}")
