"""Drive the cart back and forth, faster each time, and record position, speed and current.

The cart MOVES up to 25 cm to each side of the middle, at up to 50 cm/s, for about half a
minute. The pendulum must be off, and the emergency stop within reach. Nothing is saved on
the ODrive.

All samples are stored in data/cart/. analysis/cart.py calculates the moving mass and the
friction from them.

Run find_rail_ends.py first. It prints the two ends, which this script needs. They are only
valid until the ODrive restarts.

Usage: venv/bin/python tools/odrive/measure_cart.py <roller end in cm> <motor end in cm>
"""

import csv
import sys
import time
from datetime import datetime
from pathlib import Path

import odrive
from odrive.enums import (
    AXIS_STATE_CLOSED_LOOP_CONTROL,
    AXIS_STATE_IDLE,
    CONTROL_MODE_POSITION_CONTROL,
    INPUT_MODE_TRAP_TRAJ,
)
from odrive.utils import dump_errors

DATA_FOLDER = Path(__file__).resolve().parents[2] / "data" / "cart"
COLUMNS = ["time_s", "target_speed_cm_per_s", "target_acceleration_cm_per_s2", "position_cm",
           "speed_cm_per_s", "current_a"]

CM_PER_TURN = 6.0      # 30 teeth, 2 mm between them
MOVES = [(10, 50), (20, 100), (30, 150), (40, 200), (40, 300), (50, 400)]  # cm/s and cm/s2
DISTANCE = 25.0        # cm to each side of the middle
USED_SHARE = 0.8       # share of the rail that the cart must stay within
SPEED_LIMIT = 70.0     # cm/s, the ODrive turns the motor off at 1.2 times this
MAX_CURRENT = 2.0      # ampere
MAX_BEHIND = 2.0       # cm the cart may be away from where it should be
PAUSE = 0.5            # seconds standing still after each move
WATCHDOG = 0.1         # seconds without contact before the ODrive turns the motor off
CURRENT_FILTER = 0.05  # averages the measured current over about 2.5 ms


def has_errors(odrv, axis):
    return bool(odrv.error or axis.error or axis.motor.error or axis.encoder.error
                or axis.controller.error)


def move(axis, target, speed, acceleration, limits, samples):
    """Move to a position in cm, and record all the way there and through the pause."""
    trajectory = axis.trap_traj.config
    trajectory.vel_limit = speed / CM_PER_TURN
    trajectory.accel_limit = acceleration / CM_PER_TURN
    trajectory.decel_limit = acceleration / CM_PER_TURN
    distance = abs(target - axis.encoder.pos_estimate * CM_PER_TURN)
    end = time.monotonic() + distance / speed + speed / acceleration + PAUSE
    axis.controller.input_pos = target / CM_PER_TURN
    while time.monotonic() < end:
        axis.watchdog_feed()
        position = axis.encoder.pos_estimate * CM_PER_TURN
        samples.append((time.monotonic(), speed, acceleration, position,
                        axis.encoder.vel_estimate * CM_PER_TURN,
                        axis.motor.current_control.Iq_measured))
        if axis.current_state != AXIS_STATE_CLOSED_LOOP_CONTROL:
            sys.exit(f"Stopped at {position:+.2f} cm: the ODrive turned the motor off.")
        if not limits[0] < position < limits[1]:
            sys.exit(f"Stopped at {position:+.2f} cm: outside the {100 * USED_SHARE:.0f}% limits.")
        if abs(axis.controller.pos_setpoint * CM_PER_TURN - position) > MAX_BEHIND:
            sys.exit(f"Stopped at {position:+.2f} cm: the cart does not follow. Is it stuck?")


def save(samples, information):
    """Store the samples as .csv, with the information in # lines at the top."""
    DATA_FOLDER.mkdir(parents=True, exist_ok=True)
    path = DATA_FOLDER / f"moves-{datetime.now():%Y-%m-%d-%H%M%S}.csv"
    start = samples[0][0]
    with open(path, "x", newline="") as file:
        for name, value in information.items():
            file.write(f"# {name}: {value}\n")
        writer = csv.writer(file, lineterminator="\n")
        writer.writerow(COLUMNS)
        for sample in samples:
            writer.writerow([f"{sample[0] - start:.5f}", sample[1], sample[2],
                             *(f"{value:.5f}" for value in sample[3:])])
    return path


if len(sys.argv) != 3:
    sys.exit("Give the two ends from find_rail_ends.py, for example: measure_cart.py -41.4 35.7")
low, high = float(sys.argv[1]), float(sys.argv[2])
middle = (low + high) / 2
half = USED_SHARE * (high - low) / 2
limits = (middle - half, middle + half)
if DISTANCE > half - 3:
    sys.exit("Stopped: the rail is too short for this test, or the ends are in the wrong order.")

print("Looking for the ODrive...")
odrv = odrive.find_any(timeout=10)
axis = odrv.axis0  # the cart motor is connected to M0

if axis.current_state != AXIS_STATE_IDLE:
    sys.exit("Stopped: the motor is not idle. Is another program using it?")

if has_errors(odrv, axis):
    dump_errors(odrv)
    sys.exit("Stopped: the ODrive has errors.")

if not axis.motor.is_calibrated or not axis.encoder.is_ready:
    sys.exit("Stopped: the motor is not ready. Run find_index.py and find_rail_ends.py first.")

if not (axis.max_endstop.config.enabled and axis.min_endstop.config.enabled):
    sys.exit("Stopped: the end switches are not turned on. Run configure.py.")

position = axis.encoder.pos_estimate * CM_PER_TURN
print(f"Middle:   {middle:+.2f} cm")
print(f"Limits:   {limits[0]:+.2f} to {limits[1]:+.2f} cm")
print(f"Cart now: {position:+.2f} cm")
if abs(position - middle) > DISTANCE:
    sys.exit("Stopped: the cart is too far from the middle.")

print(f"The cart MOVES {DISTANCE:.0f} cm to each side of the middle, at up to {MOVES[-1][0]} cm/s.")
if input("Pendulum off, cart near the middle, and emergency stop within reach? Type yes to start: ") != "yes":
    sys.exit("Stopped: nothing was done.")

config = axis.controller.config
trajectory = axis.trap_traj.config
current_control = axis.motor.current_control
before = (config.control_mode, config.input_mode, config.vel_limit, config.pos_gain,
          config.vel_gain, config.vel_integrator_gain, axis.motor.config.torque_lim,
          current_control.I_measured_report_filter_k,
          trajectory.vel_limit, trajectory.accel_limit, trajectory.decel_limit)
information = {
    "torque_constant_nm_per_a": round(axis.motor.config.torque_constant, 6),
    "cm_per_turn": CM_PER_TURN,
    "roller_end_cm": low,
    "motor_end_cm": high,
    "pendulum": "off",
}
samples = []
try:
    config.control_mode = CONTROL_MODE_POSITION_CONTROL
    config.input_mode = INPUT_MODE_TRAP_TRAJ
    config.vel_limit = SPEED_LIMIT / CM_PER_TURN
    config.pos_gain = 10.0             # turns/s per turn
    config.vel_gain = 0.03             # Nm per turn/s
    config.vel_integrator_gain = 0.15  # Nm per turn
    axis.motor.config.torque_lim = MAX_CURRENT * axis.motor.config.torque_constant
    current_control.I_measured_report_filter_k = CURRENT_FILTER

    axis.config.watchdog_timeout = WATCHDOG
    axis.watchdog_feed()
    axis.config.enable_watchdog = True
    axis.requested_state = AXIS_STATE_CLOSED_LOOP_CONTROL  # holds the cart where it is
    end = time.monotonic() + 0.2
    while time.monotonic() < end:
        axis.watchdog_feed()

    move(axis, middle - DISTANCE, *MOVES[0], limits, samples)
    for speed, acceleration in MOVES:
        print(f"{speed} cm/s, {acceleration} cm/s2", flush=True)
        for side in (1, -1):
            move(axis, middle + side * DISTANCE, speed, acceleration, limits, samples)
    move(axis, middle, *MOVES[1], limits, samples)
finally:
    axis.requested_state = AXIS_STATE_IDLE  # also after Ctrl+C: motor off
    axis.config.enable_watchdog = False
    (config.control_mode, config.input_mode, config.vel_limit, config.pos_gain,
     config.vel_gain, config.vel_integrator_gain, axis.motor.config.torque_lim,
     current_control.I_measured_report_filter_k,
     trajectory.vel_limit, trajectory.accel_limit, trajectory.decel_limit) = before
    if has_errors(odrv, axis):
        dump_errors(odrv)
    if samples:
        path = save(samples, information)
        print(f"{len(samples)} samples stored in {path}")

print("Done. The motor is off.")
print(f"Now run: venv/bin/python analysis/cart.py {path.relative_to(DATA_FOLDER.parents[1])}")
