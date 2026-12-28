"""Give the motor a small torque each way, and compare the commanded and measured current.

The motor TURNS, up to 2 turns per second. Be in the room, with the belt off, the
shaft free and the emergency stop within reach. Nothing is saved on the ODrive.

Run calibrate.py first if the ODrive has restarted, to find the index pulse.

Usage: venv/bin/python tools/odrive/test_torque.py [ampere]
"""

import statistics
import sys
import time

import odrive
from odrive.enums import (
    AXIS_STATE_CLOSED_LOOP_CONTROL,
    AXIS_STATE_IDLE,
    CONTROL_MODE_TORQUE_CONTROL,
    INPUT_MODE_PASSTHROUGH,
)
from odrive.utils import dump_errors

MAX_CURRENT = 0.5    # ampere, the most this test allows
SPEED_LIMIT = 2.0    # turns per second
SPEED_GAIN = 0.01    # Nm per turn/s, how gently the torque is reduced near the limit
WATCHDOG = 0.25      # seconds without contact before the ODrive turns the motor off
PUSH_TIME = 1.0      # seconds with torque
COAST_TIME = 1.0     # seconds with zero torque afterwards
CURRENT_FILTER = 0.01  # averages the measured current over about 12 ms, 1 is no filter


def has_errors(odrv, axis):
    return bool(odrv.error or axis.error or axis.motor.error or axis.encoder.error
                or axis.controller.error)


def hold_torque(axis, torque, seconds):
    """Command a torque for some time. Returns commanded current, measured current and speed."""
    samples = []
    axis.controller.input_torque = torque
    end = time.monotonic() + seconds
    while time.monotonic() < end:
        axis.watchdog_feed()
        if axis.current_state != AXIS_STATE_CLOSED_LOOP_CONTROL:
            break  # the ODrive turned the motor off because of an error
        samples.append((
            axis.motor.current_control.Iq_setpoint,
            axis.motor.current_control.Iq_measured,
            axis.encoder.vel_estimate,
        ))
    return samples


def push(odrv, axis, current):
    """Turn the motor on, give a torque and then zero, and turn it off again."""
    config = axis.controller.config
    current_control = axis.motor.current_control
    before = (config.control_mode, config.input_mode, config.vel_limit, config.vel_gain)
    filter_before = current_control.I_measured_report_filter_k
    start = axis.encoder.pos_estimate
    try:
        config.control_mode = CONTROL_MODE_TORQUE_CONTROL
        config.input_mode = INPUT_MODE_PASSTHROUGH
        config.vel_limit = SPEED_LIMIT
        config.vel_gain = SPEED_GAIN
        axis.controller.input_torque = 0
        # A single reading has more noise than the current we measure. The filter only
        # changes the reported value, not how the motor is controlled.
        current_control.I_measured_report_filter_k = CURRENT_FILTER

        axis.config.watchdog_timeout = WATCHDOG
        axis.watchdog_feed()
        axis.config.enable_watchdog = True

        axis.requested_state = AXIS_STATE_CLOSED_LOOP_CONTROL
        time.sleep(0.1)  # give the ODrive time to start
        pushed = hold_torque(axis, current * axis.motor.config.torque_constant, PUSH_TIME)
        moved = axis.encoder.pos_estimate - start
        coasted = hold_torque(axis, 0, COAST_TIME)
    finally:
        axis.requested_state = AXIS_STATE_IDLE  # also after Ctrl+C: motor off
        axis.controller.input_torque = 0
        axis.config.enable_watchdog = False
        config.control_mode, config.input_mode, config.vel_limit, config.vel_gain = before
        current_control.I_measured_report_filter_k = filter_before

    if has_errors(odrv, axis) or not pushed or not coasted:
        dump_errors(odrv)
        sys.exit("Stopped: the ODrive turned the motor off.")

    print(f"  Asked for:         {current:+.3f} A")
    commanded = statistics.mean(s[0] for s in pushed)
    measured = statistics.mean(s[1] for s in pushed)
    print(f"  Commanded current: {commanded:+.3f} A on average, after the speed limit")
    print(f"  Measured current:  {measured:+.3f} A on average, difference {measured - commanded:+.3f} A")
    print(f"  Movement:          {moved:+.2f} turns")
    print(f"  Highest speed:     {max((s[2] for s in pushed), key=abs):+.2f} turns/s")
    print(f"  Speed at the end:  {coasted[-1][2]:+.2f} turns/s, after {COAST_TIME} s with zero torque")
    if abs(moved) < 0.05:
        print("  It hardly moved, so the torque may be less than the friction.")


current = float(sys.argv[1]) if len(sys.argv) > 1 else 0.2
if not 0 < current <= MAX_CURRENT:
    sys.exit(f"Stopped: the current must be above 0 and at most {MAX_CURRENT} A.")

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

for direction, value in (("POSITIVE", current), ("NEGATIVE", -current)):
    print()
    print(f"{direction} torque: {value:+.2f} A for {PUSH_TIME} s. The motor TURNS.")
    if input("Belt off, shaft free, and emergency stop within reach? Type yes to start: ") != "yes":
        sys.exit("Stopped: the test was not finished.")
    push(odrv, axis, value)

print()
print("Done. The motor is off, and nothing is saved.")
