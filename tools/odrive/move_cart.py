"""Move the cart slowly a short distance each way, and back to where it started.

The cart MOVES. Start with it in the middle of the rail, with the pendulum secured, and be
at the emergency stop. Nothing is saved on the ODrive.

Run calibrate.py first if the ODrive has restarted, to find the index pulse. That moves the
cart up to 6.4 cm one way.

Usage: venv/bin/python tools/odrive/move_cart.py [distance in cm]
"""

import statistics
import sys
import time

import odrive
from odrive.enums import (
    AXIS_STATE_CLOSED_LOOP_CONTROL,
    AXIS_STATE_IDLE,
    CONTROL_MODE_VELOCITY_CONTROL,
    INPUT_MODE_VEL_RAMP,
)
from odrive.utils import dump_errors

CM_PER_TURN = 6.4      # 32 teeth, 2 mm between them
MAX_DISTANCE = 20.0    # cm, the most this script allows
MARGIN = 2.0           # cm past the distance before the motor is turned off
SPEED = 5.0            # cm/s
SPEED_LIMIT = 15.0     # cm/s, the ODrive turns the motor off at 1.2 times this
RAMP = 25.0            # cm/s, per second
MAX_CURRENT = 1.0      # ampere, about 2.6 N on the cart
WATCHDOG = 0.1         # seconds without contact before the ODrive turns the motor off


def has_errors(odrv, axis):
    return bool(odrv.error or axis.error or axis.motor.error or axis.encoder.error
                or axis.controller.error)


def position(axis):
    return axis.encoder.pos_estimate * CM_PER_TURN


def drive_to(axis, start, target, distance):
    """Drive slowly to a position in cm from the start. Returns the average current on the way."""
    direction = 1 if target > position(axis) - start else -1
    timeout = time.monotonic() + 2 * abs(target - (position(axis) - start)) / SPEED + 2
    currents = []
    axis.controller.input_vel = direction * SPEED / CM_PER_TURN
    while True:
        axis.watchdog_feed()
        now = position(axis) - start
        if axis.current_state != AXIS_STATE_CLOSED_LOOP_CONTROL:
            sys.exit("Stopped: the ODrive turned the motor off.")
        if abs(now) > distance + MARGIN:
            sys.exit(f"Stopped: the cart went too far, {now:+.1f} cm.")
        if time.monotonic() > timeout:
            sys.exit(f"Stopped: the cart did not get there, it is at {now:+.1f} cm. Is something in the way?")
        if direction * (now - target) >= 0:
            break
        currents.append(axis.motor.current_control.Iq_measured)

    axis.controller.input_vel = 0
    end = time.monotonic() + 0.7
    while time.monotonic() < end:
        axis.watchdog_feed()
        time.sleep(0.01)
    middle = currents[len(currents) // 4:] or [0.0]  # without the start of the movement
    return statistics.mean(middle)


distance = float(sys.argv[1]) if len(sys.argv) > 1 else 5.0
if not 1 <= distance <= MAX_DISTANCE:
    sys.exit(f"Stopped: the distance must be from 1 to {MAX_DISTANCE:.0f} cm.")

print("Looking for the ODrive...")
odrv = odrive.find_any(timeout=10)
axis = odrv.axis0  # the cart motor is connected to M0

if axis.current_state != AXIS_STATE_IDLE:
    sys.exit("Stopped: the motor is not idle. Is another program using it?")

if has_errors(odrv, axis):
    dump_errors(odrv)
    sys.exit("Stopped: the ODrive has errors.")

if not axis.motor.is_calibrated or not axis.encoder.is_ready:
    sys.exit("Stopped: the motor is not ready. Run calibrate.py, and do the index search.")

print(f"The cart MOVES {distance:.0f} cm the positive way, then {distance:.0f} cm the negative way, and back.")
if input("Cart in the middle, pendulum secured, and emergency stop within reach? Type yes to start: ") != "yes":
    sys.exit("Stopped: nothing was done.")

config = axis.controller.config
current_control = axis.motor.current_control
before = (config.control_mode, config.input_mode, config.vel_limit, config.vel_gain,
          config.vel_integrator_gain, config.vel_ramp_rate, axis.motor.config.torque_lim,
          current_control.I_measured_report_filter_k)
start = position(axis)
try:
    config.control_mode = CONTROL_MODE_VELOCITY_CONTROL
    config.input_mode = INPUT_MODE_VEL_RAMP
    config.vel_limit = SPEED_LIMIT / CM_PER_TURN
    config.vel_gain = 0.02            # Nm per turn/s
    config.vel_integrator_gain = 0.1  # Nm per turn
    config.vel_ramp_rate = RAMP / CM_PER_TURN
    axis.motor.config.torque_lim = MAX_CURRENT * axis.motor.config.torque_constant
    current_control.I_measured_report_filter_k = 0.01  # less noise in the measured current
    axis.controller.input_vel = 0

    axis.config.watchdog_timeout = WATCHDOG
    axis.watchdog_feed()
    axis.config.enable_watchdog = True
    axis.requested_state = AXIS_STATE_CLOSED_LOOP_CONTROL
    for _ in range(10):
        axis.watchdog_feed()
        time.sleep(0.01)

    for name, target in (("Positive way", distance), ("Back", 0), ("Negative way", -distance), ("Back", 0)):
        print(f"{name}, to {target:+.0f} cm...", flush=True)
        current = drive_to(axis, start, target, distance)
        print(f"  at {position(axis) - start:+.2f} cm, average current {current:+.3f} A", flush=True)
finally:
    axis.requested_state = AXIS_STATE_IDLE  # also after Ctrl+C: motor off
    axis.controller.input_vel = 0
    axis.config.enable_watchdog = False
    (config.control_mode, config.input_mode, config.vel_limit, config.vel_gain,
     config.vel_integrator_gain, config.vel_ramp_rate, axis.motor.config.torque_lim,
     current_control.I_measured_report_filter_k) = before
    if has_errors(odrv, axis):
        dump_errors(odrv)

print("Done. The motor is off.")
