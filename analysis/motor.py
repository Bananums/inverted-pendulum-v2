"""Calculate the torque constant and the friction of the motor, from steady speed data.

A turning motor generates a voltage that rises with the speed. How fast it rises gives the
torque constant. At a steady speed, the motor's torque only has to overcome the friction, so
the current gives the friction.

The data comes from tools/odrive/measure_motor.py.

Usage: venv/bin/python analysis/motor.py [data file]    (the newest file if left out)
"""

import csv
import math
import sys
from pathlib import Path

import numpy as np

DATA_FOLDER = Path(__file__).resolve().parents[1] / "data" / "motor"


def load(path):
    """Returns the # information as a dictionary, and the columns as arrays."""
    information = {}
    rows = []
    with open(path) as file:
        for line in file:
            if line.startswith("#"):
                name, value = line[1:].split(":", 1)
                information[name.strip()] = value.strip()
            else:
                rows.append(line)
    table = list(csv.DictReader(rows))
    return information, {name: np.array([float(row[name]) for row in table]) for name in table[0]}


def fit(speeds, values):
    """Fit values = constant * direction + slope * speed. Returns constant, slope and errors."""
    columns = np.column_stack([np.sign(speeds), speeds])
    solution = np.linalg.lstsq(columns, values, rcond=None)[0]
    return solution[0], solution[1], values - columns @ solution


def analyse(information, data):
    """Returns the averages at each speed, and the results as a dictionary."""
    steady = data["steady"] == 1
    target = data["target_turns_per_s"]
    points = [steady & (target == speed) for speed in np.unique(target[steady])]
    speeds, currents, voltages = (np.array([data[name][point].mean() for point in points])
                                  for name in ("speed_turns_per_s", "current_a", "voltage_v"))

    # The generated voltage is what is left after the voltage over the resistance.
    generated = voltages - float(information["phase_resistance_ohm"]) * currents
    voltage_offset, volt_per_speed, voltage_errors = fit(speeds, generated)
    # Torque x speed = 3/2 x voltage x current, with the speed in rad/s.
    torque_constant = 1.5 * volt_per_speed / (2 * math.pi)
    friction, friction_per_speed, friction_errors = fit(speeds, currents * torque_constant)
    return (speeds, currents, generated), {
        "torque_constant": torque_constant,
        "voltage_offset": voltage_offset,
        "voltage_errors": voltage_errors,
        "friction": friction,
        "friction_per_speed": friction_per_speed,
        "friction_errors": friction_errors,
    }


if __name__ == "__main__":
    path = Path(sys.argv[1]) if len(sys.argv) > 1 else max(DATA_FOLDER.glob("steady-speed-*.csv"))
    information, data = load(path)
    (speeds, currents, generated), result = analyse(information, data)
    used = float(information["torque_constant_in_use_nm_per_a"])
    measured = result["torque_constant"]

    print(f"File: {path}")
    print()
    print("   Speed        Current   Generated voltage   Friction torque")
    for speed, current, voltage in zip(speeds, currents, generated):
        print(f"{speed:+6.2f} turns/s  {current:+.3f} A  {voltage:+.4f} V           {1000 * current * measured:+.2f} mNm")
    print()
    print(f"Torque constant:   {measured:.5f} Nm/A, {100 * (measured / used - 1):+.1f}% from the {used:.5f} in use")
    print(f"  KV value:        {8.27 / measured:.0f} rpm/V")
    print(f"  Voltage offset:  {1000 * result['voltage_offset']:+.1f} mV")
    print(f"  Largest error:   {1000 * max(abs(result['voltage_errors'])):.1f} mV")
    print(f"Friction:          {1000 * result['friction']:.2f} mNm close to standstill, changing by {1000 * result['friction_per_speed']:+.3f} mNm per turn/s")
    print(f"  Largest error:   {1000 * max(abs(result['friction_errors'])):.2f} mNm")
