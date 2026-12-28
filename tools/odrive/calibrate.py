"""Calibrate the cart motor and its encoder.

Step 1 measures the motor windings: the motor beeps and may twitch.
Step 2 finds the encoder's index pulse: the motor turns slowly, one turn at most.
Step 3 measures the encoder offset: the motor turns slowly one way, and then back.
Each step asks before it starts, and so does saving the results on the ODrive.

Be in the room, with the belt off and the emergency stop within reach.

Usage: venv/bin/python tools/odrive/calibrate.py
"""

import sys
import time

import odrive
from odrive.enums import (
    AXIS_STATE_ENCODER_INDEX_SEARCH,
    AXIS_STATE_ENCODER_OFFSET_CALIBRATION,
    AXIS_STATE_IDLE,
    AXIS_STATE_MOTOR_CALIBRATION,
)
from odrive.utils import dump_errors
from fibre.libfibre import ObjectLostError  # comes with odrive

MAX_CALIBRATION_CURRENT = 2.5  # ampere, same as calibration_current in configure.py


def run(axis, state, timeout_s):
    """Start a calibration step, and wait until the ODrive is idle again."""
    try:
        axis.requested_state = state
        time.sleep(0.5)  # give the ODrive time to start
        deadline = time.monotonic() + timeout_s
        while axis.current_state != AXIS_STATE_IDLE:
            if time.monotonic() > deadline:
                sys.exit("Stopped: the calibration took too long.")
            time.sleep(0.1)
    finally:
        axis.requested_state = AXIS_STATE_IDLE  # also after Ctrl+C: motor off


print("Looking for the ODrive...")
odrv = odrive.find_any(timeout=10)
axis = odrv.axis0  # the cart motor is connected to M0

print(f"Supply voltage:       {odrv.vbus_voltage:.2f} V")
print(f"Calibration current:  {axis.motor.config.calibration_current} A")
print(f"Pole pairs:           {axis.motor.config.pole_pairs}")
print(f"Encoder:              {axis.encoder.config.cpr} counts per turn")
print(f"Motor calibrated:     {axis.motor.is_calibrated}")
print(f"Encoder calibrated:   {axis.encoder.is_ready}")

# Stop here if something is wrong, before any current goes to the motor.
if axis.current_state != AXIS_STATE_IDLE:
    sys.exit("Stopped: the motor is not idle. Is another program using it?")

if odrv.error or axis.error or axis.motor.error or axis.encoder.error:
    dump_errors(odrv)
    sys.exit("Stopped: the ODrive has errors.")

# A new or erased ODrive uses 10 A, so this also catches missing settings.
if axis.motor.config.calibration_current > MAX_CALIBRATION_CURRENT:
    sys.exit("Stopped: the calibration current is too high. Run configure.py first.")

if axis.config.calibration_lockin.current > MAX_CALIBRATION_CURRENT or not axis.encoder.config.use_index:
    sys.exit("Stopped: the index search is not configured. Run configure.py first.")

print("Ready to calibrate.")

print()
if axis.motor.is_calibrated:
    print("Step 1: motor windings. Already done, or saved earlier.")
else:
    print("Step 1: motor windings. The motor beeps and may twitch.")
    if input("Belt off, and emergency stop within reach? Type yes to start: ") != "yes":
        sys.exit("Stopped: nothing was done.")

    run(axis, AXIS_STATE_MOTOR_CALIBRATION, timeout_s=15)

    if odrv.error or axis.error or axis.motor.error or not axis.motor.is_calibrated:
        dump_errors(odrv)
        sys.exit("Stopped: the motor calibration failed.")

print(f"Resistance:           {axis.motor.config.phase_resistance:.4f} ohm")
print(f"Inductance:           {axis.motor.config.phase_inductance * 1e6:.1f} uH")

print()
print("Step 2: index search. The motor TURNS slowly one way, one turn at most.")
if input("Belt off, shaft free, and emergency stop within reach? Type yes to start: ") != "yes":
    sys.exit("Stopped: the index search was not done.")

run(axis, AXIS_STATE_ENCODER_INDEX_SEARCH, timeout_s=8)

if odrv.error or axis.error or axis.motor.error or axis.encoder.error or not axis.encoder.index_found:
    dump_errors(odrv)
    sys.exit("Stopped: the index pulse was not found.")

print("Index pulse:          found")
if axis.encoder.is_ready:
    print(f"Saved offset in use:  {axis.encoder.config.phase_offset} counts")

print()
print("Step 3: encoder offset. The motor TURNS slowly, about one turn one way and then back.")
print("Not needed if a saved offset is in use.")
if input("Belt off, shaft free, and emergency stop within reach? Type yes to start: ") != "yes":
    sys.exit("Stopped: the encoder offset was not measured.")

run(axis, AXIS_STATE_ENCODER_OFFSET_CALIBRATION, timeout_s=30)

if odrv.error or axis.error or axis.motor.error or axis.encoder.error or not axis.encoder.is_ready:
    dump_errors(odrv)
    sys.exit("Stopped: the encoder calibration failed.")

print(f"Encoder direction:    {axis.encoder.config.direction}")
print(f"Encoder offset:       {axis.encoder.config.phase_offset} counts")

print()
if input("Save these results on the ODrive? This restarts it. Type yes to save: ") != "yes":
    sys.exit("Nothing is saved. The results are lost when the ODrive restarts.")

axis.motor.config.pre_calibrated = True
axis.encoder.config.pre_calibrated = True
if not (axis.motor.config.pre_calibrated and axis.encoder.config.pre_calibrated):
    sys.exit("NOT saved: the ODrive did not accept the results.")

# Losing contact with the ODrive means that it restarted, so the save worked.
try:
    saved = odrv.save_configuration()
except ObjectLostError:
    saved = True

if saved:
    print("Saved, and the ODrive is restarting. Now run scripts/setup-linux.sh")
else:
    print("NOT saved.")
