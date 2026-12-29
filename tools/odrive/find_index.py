"""Find the motor encoder's index pulse. Needed after every restart of the ODrive.

The motor TURNS slowly one way, one turn at most. With the belt on, the cart moves up to
6.4 cm, so place it near the middle of the rail. Nothing is saved.

Errors from the end switches are cleared first. Any other error stops the script.

Uses the windings and encoder offset saved by calibrate.py.

Usage: venv/bin/python tools/odrive/find_index.py
"""

import sys
import time

import odrive
from odrive.enums import (
    AXIS_ERROR_MAX_ENDSTOP_PRESSED,
    AXIS_ERROR_MIN_ENDSTOP_PRESSED,
    AXIS_STATE_ENCODER_INDEX_SEARCH,
    AXIS_STATE_IDLE,
)
from odrive.utils import dump_errors

MAX_CURRENT = 2.5  # ampere, same as calibration_lockin.current in configure.py
TIMEOUT = 8.0      # seconds, one turn takes about 3.5
SWITCH_ERRORS = AXIS_ERROR_MAX_ENDSTOP_PRESSED | AXIS_ERROR_MIN_ENDSTOP_PRESSED


def has_errors(odrv, axis):
    return bool(odrv.error or axis.error or axis.motor.error or axis.encoder.error)


print("Looking for the ODrive...")
odrv = odrive.find_any(timeout=10)
axis = odrv.axis0  # the cart motor is connected to M0

if axis.current_state != AXIS_STATE_IDLE:
    sys.exit("Stopped: the motor is not idle. Is another program using it?")

if axis.max_endstop.endstop_state or axis.min_endstop.endstop_state:
    sys.exit("Stopped: an end switch is pressed. Push the cart towards the middle.")

only_switch_errors = axis.error and not (
    axis.error & ~SWITCH_ERRORS or odrv.error or axis.motor.error
    or axis.encoder.error or axis.controller.error)
if only_switch_errors:
    odrv.clear_errors()
    print("Cleared the errors from the end switches.")

if has_errors(odrv, axis):
    dump_errors(odrv)
    sys.exit("Stopped: the ODrive has errors.")

if axis.encoder.index_found and axis.encoder.is_ready:
    sys.exit("The index pulse is already found. Nothing to do.")

# A new or erased ODrive uses 10 A, so this also catches missing settings.
if axis.config.calibration_lockin.current > MAX_CURRENT or not axis.encoder.config.use_index:
    sys.exit("Stopped: the index search is not configured. Run configure.py first.")

if not axis.motor.is_calibrated or not axis.encoder.config.pre_calibrated:
    sys.exit("Stopped: no saved calibration. Take the belt off and run calibrate.py first.")

print("The motor TURNS slowly one way, and the cart moves up to 6.4 cm.")
if input("Cart near the middle, and emergency stop within reach? Type yes to start: ") != "yes":
    sys.exit("Stopped: nothing was done.")

try:
    axis.requested_state = AXIS_STATE_ENCODER_INDEX_SEARCH
    time.sleep(0.5)  # give the ODrive time to start
    deadline = time.monotonic() + TIMEOUT
    while axis.current_state != AXIS_STATE_IDLE:
        if time.monotonic() > deadline:
            sys.exit("Stopped: the index search took too long.")
        time.sleep(0.1)
finally:
    axis.requested_state = AXIS_STATE_IDLE  # also after Ctrl+C: motor off

if has_errors(odrv, axis) or not axis.encoder.index_found or not axis.encoder.is_ready:
    dump_errors(odrv)
    sys.exit("Stopped: the index pulse was not found.")

print("Index pulse found. The motor is off, and ready to use.")
