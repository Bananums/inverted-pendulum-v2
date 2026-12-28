"""Turn the motor at steady speeds, and record speed, current and voltage.

The motor TURNS, up to 10 turns per second, for about a minute. Be in the room, with the
belt off, the shaft free and the emergency stop within reach. Nothing is saved on the ODrive.

All samples are stored in data/motor/. analysis/motor.py calculates the torque constant and
the friction from them.

Run calibrate.py first if the ODrive has restarted, to find the index pulse.

Usage: venv/bin/python tools/odrive/measure_motor.py
"""

import csv
import statistics
import sys
import time
from datetime import datetime
from pathlib import Path

import odrive
from odrive.enums import (
    AXIS_STATE_CLOSED_LOOP_CONTROL,
    AXIS_STATE_IDLE,
    CONTROL_MODE_VELOCITY_CONTROL,
    INPUT_MODE_VEL_RAMP,
)
from odrive.utils import dump_errors

DATA_FOLDER = Path(__file__).resolve().parents[2] / "data" / "motor"
COLUMNS = ["time_s", "target_turns_per_s", "steady", "position_turns", "speed_turns_per_s",
           "current_a", "voltage_v"]

SPEEDS = [2, 4, 6, 8, 10]  # turns per second, each way
RAMP = 10.0            # turns per second, per second
SPEED_LIMIT = 12.0     # turns per second
MAX_CURRENT = 1.0      # ampere
SETTLE_TIME = 1.0      # seconds at a speed before measuring
MEASURE_TIME = 3.0     # seconds
WATCHDOG = 0.25        # seconds without contact before the ODrive turns the motor off
CURRENT_FILTER = 0.01  # averages the measured current over about 12 ms


def has_errors(odrv, axis):
    return bool(odrv.error or axis.error or axis.motor.error or axis.encoder.error
                or axis.controller.error)


def record(axis, target, seconds, steady, samples):
    """Command a speed for some time, and add a sample to the list about every 10 ms."""
    axis.controller.input_vel = target
    end = time.monotonic() + seconds
    while time.monotonic() < end:
        axis.watchdog_feed()
        samples.append((
            time.monotonic(),
            target,
            int(steady),
            axis.encoder.pos_estimate,
            axis.encoder.vel_estimate,
            axis.motor.current_control.Iq_measured,
            # the voltage that the current control settles at, without the noise
            axis.motor.current_control.v_current_control_integral_q,
        ))
    if axis.current_state != AXIS_STATE_CLOSED_LOOP_CONTROL:
        sys.exit("Stopped: the ODrive turned the motor off.")


def save(samples, information):
    """Store the samples as .csv, with the information in # lines at the top."""
    DATA_FOLDER.mkdir(parents=True, exist_ok=True)
    path = DATA_FOLDER / f"steady-speed-{datetime.now():%Y-%m-%d-%H%M%S}.csv"
    start = samples[0][0]
    with open(path, "x", newline="") as file:
        for name, value in information.items():
            file.write(f"# {name}: {value}\n")
        writer = csv.writer(file, lineterminator="\n")
        writer.writerow(COLUMNS)
        for sample in samples:
            writer.writerow([f"{sample[0] - start:.4f}", sample[1], sample[2],
                             *(f"{value:.5f}" for value in sample[3:])])
    return path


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

print(f"The motor TURNS at up to {max(SPEEDS)} turns/s, first one way and then the other.")
if input("Belt off, shaft free, and emergency stop within reach? Type yes to start: ") != "yes":
    sys.exit("Stopped: nothing was done.")

config = axis.controller.config
current_control = axis.motor.current_control
before = (config.control_mode, config.input_mode, config.vel_limit, config.vel_gain,
          config.vel_integrator_gain, config.vel_ramp_rate, axis.motor.config.torque_lim,
          current_control.I_measured_report_filter_k)
information = {
    "supply_voltage_v": round(odrv.vbus_voltage, 3),
    "phase_resistance_ohm": round(axis.motor.config.phase_resistance, 5),
    "pole_pairs": axis.motor.config.pole_pairs,
    "torque_constant_in_use_nm_per_a": round(axis.motor.config.torque_constant, 6),
    "belt": "off",
}
samples = []
try:
    config.control_mode = CONTROL_MODE_VELOCITY_CONTROL
    config.input_mode = INPUT_MODE_VEL_RAMP
    config.vel_limit = SPEED_LIMIT
    config.vel_gain = 0.01             # Nm per turn/s, low since only the shaft turns
    config.vel_integrator_gain = 0.05  # Nm per turn
    config.vel_ramp_rate = RAMP
    axis.motor.config.torque_lim = MAX_CURRENT * axis.motor.config.torque_constant
    current_control.I_measured_report_filter_k = CURRENT_FILTER
    axis.controller.input_vel = 0

    axis.config.watchdog_timeout = WATCHDOG
    axis.watchdog_feed()
    axis.config.enable_watchdog = True
    axis.requested_state = AXIS_STATE_CLOSED_LOOP_CONTROL
    record(axis, 0, 0.2, False, samples)

    print()
    print("   Speed      Current    Voltage")
    for direction in (1, -1):
        previous = 0
        for speed in SPEEDS:
            target = direction * speed
            record(axis, target, abs(target - previous) / RAMP + SETTLE_TIME, False, samples)
            first = len(samples)
            record(axis, target, MEASURE_TIME, True, samples)
            speeds, currents, voltages = zip(*(sample[4:] for sample in samples[first:]))
            print(f"{statistics.mean(speeds):+6.2f} turns/s  {statistics.mean(currents):+.3f} A"
                  f"  {statistics.mean(voltages):+.4f} V", flush=True)
            previous = target
        record(axis, 0, max(SPEEDS) / RAMP + 0.5, False, samples)
finally:
    axis.requested_state = AXIS_STATE_IDLE  # also after Ctrl+C: motor off
    axis.controller.input_vel = 0
    axis.config.enable_watchdog = False
    (config.control_mode, config.input_mode, config.vel_limit, config.vel_gain,
     config.vel_integrator_gain, config.vel_ramp_rate, axis.motor.config.torque_lim,
     current_control.I_measured_report_filter_k) = before
    if has_errors(odrv, axis):
        dump_errors(odrv)

path = save(samples, information)
print()
print(f"{len(samples)} samples stored in {path}")
print(f"Now run: venv/bin/python analysis/motor.py {path.relative_to(DATA_FOLDER.parents[1])}")
