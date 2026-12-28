"""Check that the ODrive turns the motor off by itself when the CAN cable is unplugged.

The motor TURNS slowly, 1 turn per second, controlled over CAN. Unplug the CAN
adapter's USB cable while it turns. The script follows the motor over the ODrive's own
USB cable, so that one must stay connected. Nothing is saved on the ODrive.

Be in the room, with the belt off, the shaft free and the emergency stop within reach.
Run calibrate.py first if the ODrive has restarted, to find the index pulse.

Usage: venv/bin/python tools/odrive/test_watchdog.py
"""

import socket
import struct
import sys
import time

import odrive
from odrive.enums import (
    AXIS_ERROR_WATCHDOG_TIMER_EXPIRED,
    AXIS_STATE_CLOSED_LOOP_CONTROL,
    AXIS_STATE_IDLE,
    CONTROL_MODE_VELOCITY_CONTROL,
    INPUT_MODE_PASSTHROUGH,
)
from odrive.utils import dump_errors

SPEED = 1.0          # turns per second
SPEED_LIMIT = 2.0    # turns per second
MAX_CURRENT = 1.0    # ampere
WATCHDOG = 0.1       # seconds without a CAN message before the ODrive turns the motor off
SEND_INTERVAL = 0.01 # seconds between speed commands
TIME_TO_UNPLUG = 30  # seconds
SET_INPUT_VEL = 0x00D  # CAN message for M0: speed and extra torque


def has_errors(odrv, axis):
    return bool(odrv.error or axis.error or axis.motor.error or axis.encoder.error
                or axis.controller.error)


def send_speed(can, speed):
    """Send a speed over CAN. Linux can accept messages for a while after an unplug."""
    data = struct.pack("<ff", speed, 0.0)
    try:
        can.send(struct.pack("=IB3x8s", SET_INPUT_VEL, len(data), data))
    except OSError:
        pass  # the adapter is gone


def received_any(can):
    """Read all waiting CAN messages. Returns True if there were any."""
    received = False
    try:
        while can.recv(16):
            received = True
    except OSError:
        pass  # no more messages, or the adapter is gone
    return received


def run(axis, can):
    """Turn the motor until it is off, or time is up.

    The ODrive sends its position every 2 ms, also when the motor is off, so CAN was lost
    when the last message arrived. Returns if CAN was lost, that time, when the motor was off
    and when it was at rest.
    """
    print(f"Turning. Unplug the CAN adapter's USB cable within {TIME_TO_UNPLUG} seconds.", flush=True)
    received_any(can)
    last_received = time.monotonic()
    end = last_received + TIME_TO_UNPLUG
    motor_off = None
    while time.monotonic() < min(end, last_received + 1.0):
        send_speed(can, SPEED)
        if received_any(can):
            last_received = time.monotonic()
        if axis.current_state != AXIS_STATE_CLOSED_LOOP_CONTROL:
            motor_off = time.monotonic()
            break
        time.sleep(SEND_INTERVAL)

    if not motor_off:
        lost = time.monotonic() > last_received + 0.5
        return lost, last_received, None, None

    while abs(axis.encoder.vel_estimate) > 0.05 and time.monotonic() < motor_off + 5:
        pass
    at_rest = time.monotonic()

    received_any(can)
    time.sleep(0.1)
    lost = not received_any(can)
    return lost, last_received, motor_off, at_rest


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

can = socket.socket(socket.AF_CAN, socket.SOCK_RAW, socket.CAN_RAW)
can.bind(("can0",))
can.setblocking(False)

print(f"The motor TURNS at {SPEED} turn/s until the CAN adapter is unplugged.")
if input("Belt off, shaft free, and emergency stop within reach? Type yes to start: ") != "yes":
    sys.exit("Stopped: nothing was done.")

config = axis.controller.config
before = (config.control_mode, config.input_mode, config.vel_limit, config.vel_gain,
          config.vel_integrator_gain, axis.motor.config.torque_lim)
try:
    config.control_mode = CONTROL_MODE_VELOCITY_CONTROL
    config.input_mode = INPUT_MODE_PASSTHROUGH
    config.vel_limit = SPEED_LIMIT
    config.vel_gain = 0.01             # Nm per turn/s, low since only the shaft turns
    config.vel_integrator_gain = 0.05  # Nm per turn
    axis.motor.config.torque_lim = MAX_CURRENT * axis.motor.config.torque_constant
    axis.controller.input_vel = 0

    axis.config.watchdog_timeout = WATCHDOG
    axis.watchdog_feed()
    axis.config.enable_watchdog = True
    axis.requested_state = AXIS_STATE_CLOSED_LOOP_CONTROL
    for _ in range(10):  # keep the watchdog satisfied while the ODrive starts
        send_speed(can, 0)
        time.sleep(SEND_INTERVAL)

    lost, last_received, motor_off, at_rest = run(axis, can)
    watchdog_expired = bool(axis.error & AXIS_ERROR_WATCHDOG_TIMER_EXPIRED)
finally:
    axis.requested_state = AXIS_STATE_IDLE  # also after Ctrl+C: motor off
    axis.controller.input_vel = 0
    axis.config.enable_watchdog = False
    (config.control_mode, config.input_mode, config.vel_limit, config.vel_gain,
     config.vel_integrator_gain, axis.motor.config.torque_lim) = before

if motor_off and lost and watchdog_expired:
    print(f"Motor off after:      {motor_off - last_received:.2f} s without CAN (limit {WATCHDOG} s)")
    print(f"Motor at rest after:  {at_rest - last_received:.2f} s")
    print("PASSED: the watchdog turned the motor off.")
    odrv.clear_errors()  # the watchdog error was expected
    print("Plug the CAN adapter in again, and run scripts/setup-linux.sh")
elif lost and not motor_off:
    sys.exit("FAILED: the motor was still on 1 s after CAN was lost. The script turned it off.")
elif not motor_off:
    sys.exit("Not tested: the CAN adapter was not unplugged. The motor is off.")
else:
    dump_errors(odrv)
    sys.exit("Stopped: the ODrive turned the motor off for another reason.")
