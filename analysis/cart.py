"""Calculate the moving mass and the friction of the cart.

The motor's force has to speed up the mass and overcome the friction:

    force = mass x acceleration + friction x direction + friction per speed x speed + offset

The offset is a force that always points the same way, for example from a rail that is not
level. Calculating the acceleration from the measured speed gives a lot of noise. The equation
is therefore summed over short pieces of time, so that it uses the change in speed instead.

The data comes from tools/odrive/measure_cart.py.

Usage: venv/bin/python analysis/cart.py [data file]    (the newest file if left out)
"""

import math
import sys
from pathlib import Path

import numpy as np

from motor import load

DATA_FOLDER = Path(__file__).resolve().parents[1] / "data" / "cart"
PIECE = 0.1      # seconds
MOVING = 0.02    # m/s, slower pieces are left out since the friction is unclear there


def analyse(information, data):
    """Returns the solution, its uncertainty, and force, calculated force and speed of each piece."""
    time = data["time_s"]
    speed = data["speed_cm_per_s"] / 100
    radius = float(information["cm_per_turn"]) / 100 / (2 * math.pi)
    force = data["current_a"] * float(information["torque_constant_nm_per_a"]) / radius

    rows, forces = [], []
    first = 0
    while True:
        last = np.searchsorted(time, time[first] + PIECE)
        if last >= len(time):
            break
        piece = slice(first, last + 1)
        if np.all(speed[piece] > MOVING) or np.all(speed[piece] < -MOVING):
            duration = time[last] - time[first]
            average_speed = np.trapezoid(speed[piece], time[piece]) / duration
            rows.append([(speed[last] - speed[first]) / duration, np.sign(average_speed),
                         average_speed, 1.0])
            forces.append(np.trapezoid(force[piece], time[piece]) / duration)
        first = last
    rows, forces = np.array(rows), np.array(forces)
    solution = np.linalg.lstsq(rows, forces, rcond=None)[0]
    errors = forces - rows @ solution
    variance = errors @ errors / (len(forces) - len(solution))
    uncertainty = np.sqrt(np.diag(variance * np.linalg.inv(rows.T @ rows)))
    return solution, uncertainty, rows, forces, errors


if __name__ == "__main__":
    path = Path(sys.argv[1]) if len(sys.argv) > 1 else max(DATA_FOLDER.glob("moves-*.csv"))
    information, data = load(path)
    solution, uncertainty, rows, forces, errors = analyse(information, data)

    print(f"File: {path}")
    print(f"{len(data['time_s'])} samples, {len(forces)} pieces of {PIECE} s")
    print()
    for name, value, error, unit in zip(
            ("Moving mass:", "Friction:", "Friction per speed:", "Offset:"),
            solution, uncertainty, ("kg", "N", "N per m/s", "N")):
        print(f"{name:<20} {value:+.3f} +- {error:.3f} {unit}")
    print()
    print(f"Largest force:       {np.max(np.abs(forces)):.2f} N")
    print(f"Typical error:       {np.std(errors):.3f} N, largest {np.max(np.abs(errors)):.3f} N")
