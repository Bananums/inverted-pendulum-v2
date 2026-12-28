"""Measure the motor windings 10 times, and show the average and the spread.

The motor beeps and may twitch, but does not turn. Nothing is saved: the ODrive
uses the last measurement until it restarts, and then the saved one again.

Usage: venv/bin/python tools/odrive/measure_windings.py
"""

import statistics
import sys
import time

import odrive
from odrive.enums import AXIS_STATE_IDLE, AXIS_STATE_MOTOR_CALIBRATION
from odrive.utils import dump_errors

SAMPLES = 10
PAUSE = 2  # seconds between samples, so that the windings do not heat up much
MAX_CALIBRATION_CURRENT = 2.5  # ampere, same as calibration_current in configure.py


def measure(odrv, axis):
    """Measure once, and return the resistance in ohm and the inductance in uH."""
    try:
        axis.requested_state = AXIS_STATE_MOTOR_CALIBRATION
        time.sleep(0.5)  # give the ODrive time to start
        deadline = time.monotonic() + 15
        while axis.current_state != AXIS_STATE_IDLE:
            if time.monotonic() > deadline:
                sys.exit("Stopped: the measurement took too long.")
            time.sleep(0.1)
    finally:
        axis.requested_state = AXIS_STATE_IDLE  # also after Ctrl+C: motor off

    if odrv.error or axis.error or axis.motor.error:
        dump_errors(odrv)
        sys.exit("Stopped: the measurement failed.")

    return axis.motor.config.phase_resistance, axis.motor.config.phase_inductance * 1e6


def show(name, values, unit):
    mean = statistics.mean(values)
    spread = statistics.stdev(values)
    print(f"{name}  average {mean:.4f} {unit}, standard deviation {spread:.4f} {unit} "
          f"({100 * spread / mean:.2f}%), from {min(values):.4f} to {max(values):.4f}")


print("Looking for the ODrive...")
odrv = odrive.find_any(timeout=10)
axis = odrv.axis0  # the cart motor is connected to M0

# Stop here if something is wrong, before any current goes to the motor.
if axis.current_state != AXIS_STATE_IDLE:
    sys.exit("Stopped: the motor is not idle. Is another program using it?")

if odrv.error or axis.error or axis.motor.error:
    dump_errors(odrv)
    sys.exit("Stopped: the ODrive has errors.")

if axis.motor.config.calibration_current > MAX_CALIBRATION_CURRENT:
    sys.exit("Stopped: the calibration current is too high. Run configure.py first.")

print(f"{SAMPLES} measurements at {axis.motor.config.calibration_current} A. The motor beeps each time.")
if input("Emergency stop within reach? Type yes to start: ") != "yes":
    sys.exit("Stopped: nothing was done.")

resistances = []
inductances = []
for i in range(SAMPLES):
    if i > 0:
        time.sleep(PAUSE)
    resistance, inductance = measure(odrv, axis)
    resistances.append(resistance)
    inductances.append(inductance)
    print(f"{i + 1:3}  {resistance:.4f} ohm  {inductance:.2f} uH")

print()
show("Resistance:", resistances, "ohm")
show("Inductance:", inductances, "uH")
