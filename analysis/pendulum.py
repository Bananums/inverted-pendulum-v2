"""Calculate the pendulum's zero, inertia and friction from a free swing.

A model of the pendulum is swung from the same start as the real one, and its numbers are
changed until the two swings match:

    inertia x angular acceleration =
        -m g l sin(angle) - viscous x speed - dry x direction - air x speed^2 x direction

Mass and balance point are weighed and measured, the rest comes from the swing. The data comes
from apps/linux/diagnostics/record_pendulum, with the cart held still.

Usage: venv/bin/python analysis/pendulum.py [data file]    (the newest file if left out)
"""

import math
import sys
from pathlib import Path

import numpy as np

from motor import load

DATA_FOLDER = Path(__file__).resolve().parents[1] / "data" / "pendulum"
MASS = 0.075           # kg
BALANCE_POINT = 0.42   # m from the pivot
GRAVITY = 9.81         # m/s2
STEP = 0.005           # seconds
SMALLEST_SWING = 2.0   # degrees, smaller swings are left out


def simulate(numbers, duration):
    """Returns the angle at each step. Numbers: frequency, viscous, dry, air, angle, speed."""
    frequency, viscous, dry, air, angle, speed = numbers

    def acceleration(angle, speed):
        return (-frequency**2 * math.sin(angle) - viscous * speed
                - dry * math.tanh(speed / 0.02) - air * speed * abs(speed))

    angles = [angle]
    for _ in range(round(duration / STEP)):
        middle_speed = speed + STEP / 2 * acceleration(angle, speed)
        middle_angle = angle + STEP / 2 * speed
        speed += STEP * acceleration(middle_angle, middle_speed)
        angle += STEP * middle_speed
        angles.append(angle)
    return np.array(angles)


def fit(time, angle):
    """Least squares with numerical derivatives. Returns the numbers, incl. the zero, and errors."""
    def errors(numbers):
        model = simulate(numbers[:6], time[-1])
        return np.interp(time, np.arange(len(model)) * STEP, model) + numbers[6] - angle

    near = time < 0.05
    slope = np.polyfit(time[near], angle[near], 1)[0]
    crossings = np.nonzero(np.diff(np.sign(angle)))[0]
    period = 2 * np.mean(np.diff(time[crossings]))
    numbers = np.array([2 * math.pi / period, 0.02, 0.02, 0.01, angle[0], slope, 0.0])
    # Match the start first, and then longer and longer, so that the swings stay in step.
    full = time, angle
    small = 1e-5
    for share in (0.1, 0.25, 0.5, 1.0):
        use = full[0] <= share * full[0][-1]
        time, angle = full[0][use], full[1][use]
        damping = 1e-3
        current = errors(numbers)
        for _ in range(30):
            slopes = np.column_stack([(errors(numbers + step) - current) / small
                                      for step in small * np.eye(7)])
            normal = slopes.T @ slopes
            change = np.linalg.solve(normal + damping * np.diag(np.diag(normal)), -slopes.T @ current)
            candidate = errors(numbers + change)
            if candidate @ candidate < current @ current:
                better = 1 - (candidate @ candidate) / (current @ current)
                numbers, current, damping = numbers + change, candidate, damping / 5
                if better < 1e-6:
                    break
            else:
                damping *= 10
    return numbers, current


if __name__ == "__main__":
    path = Path(sys.argv[1]) if len(sys.argv) > 1 else max(DATA_FOLDER.glob("swing-*.csv"))
    information, data = load(path)
    counts_per_turn = int(information["counts_per_turn"])
    time, count = data["time_s"], data["count"]

    # Unwrap, and use the average of the largest and smallest count at the end as a first zero.
    angle = np.unwrap(count * 2 * math.pi / counts_per_turn)
    last = angle[time > time[-1] - 3]
    first_zero = (last.max() + last.min()) / 2
    angle = angle - first_zero

    start_angle = math.degrees(np.median(angle[:100]))

    # Start one second after the last time the angle was close to its largest, the release.
    released = np.nonzero(np.abs(angle) > 0.98 * np.abs(angle).max())[0][-1]
    swinging = np.nonzero(np.abs(angle) > math.radians(SMALLEST_SWING))[0][-1]
    begin = np.searchsorted(time, time[released] + 1)
    if swinging - begin < 1000:
        sys.exit("Stopped: less than 5 seconds of swinging was found.")
    time, angle = time[begin:swinging] - time[begin], angle[begin:swinging]

    numbers, errors = fit(time, angle)
    frequency, viscous, dry, air, _, _, zero = numbers
    inertia = MASS * GRAVITY * BALANCE_POINT / frequency**2
    zero_count = (first_zero + zero) * counts_per_turn / (2 * math.pi) % counts_per_turn

    print(f"File: {path}")
    print(f"Used {time[-1]:.0f} s of swinging, from {math.degrees(np.abs(angle[:400]).max()):.0f} "
          f"to {math.degrees(np.abs(angle[-400:]).max()):.0f} degrees")
    print()
    print(f"Held at first:       {start_angle:+.1f} degrees, so the count goes "
          f"{'up' if start_angle > 0 else 'down'} towards the side it was released from")
    print(f"Hanging still at:    count {zero_count:.1f}")
    print(f"Period, small swing: {2 * math.pi / frequency:.4f} s")
    print(f"Inertia at pivot:    {inertia:.5f} kg m2")
    print(f"Friction, viscous:   {1e6 * viscous * inertia:.1f} uNm per rad/s")
    print(f"Friction, dry:       {1e6 * dry * inertia:.1f} uNm")
    print(f"Air resistance:      {1e6 * air * inertia:.1f} uNm per (rad/s)^2")
    print(f"Typical error:       {math.degrees(np.std(errors)):.3f} degrees, "
          f"largest {math.degrees(np.abs(errors).max()):.3f}")
