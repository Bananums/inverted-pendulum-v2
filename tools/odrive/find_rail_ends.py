"""Find both ends of the rail by driving the cart gently into the end switches, and go to
the middle. This also tests that each switch turns the motor off.

The cart MOVES along the whole rail at 5 cm/s, and then to the middle at up to 15 cm/s. The pendulum must be secured or hang
freely, the cables must be able to follow the cart, and the emergency stop must be within
reach. Nothing is saved, and the positions are only valid until the ODrive restarts.

Run find_index.py first if the ODrive has restarted.

Usage: venv/bin/python tools/odrive/find_rail_ends.py
"""

import sys
import time

import odrive
from odrive.enums import (
    AXIS_ERROR_MAX_ENDSTOP_PRESSED,
    AXIS_ERROR_MIN_ENDSTOP_PRESSED,
    AXIS_STATE_CLOSED_LOOP_CONTROL,
    AXIS_STATE_IDLE,
    CONTROL_MODE_VELOCITY_CONTROL,
    INPUT_MODE_VEL_RAMP,
)
from odrive.utils import dump_errors

CM_PER_TURN = 6.4      # 32 teeth, 2 mm between them
SPEED = 5.0            # cm/s, when looking for the ends
SPEED_LIMIT = 15.0     # cm/s, the ODrive turns the motor off at 1.2 times this
RETURN_SPEED = 15.0    # cm/s, to the middle once both ends are known
RETURN_LIMIT = 25.0    # cm/s, the speed limit on the way there
SLOW_DOWN = 6.0        # cm before the target, where the cart slows down to SPEED again
RAMP = 25.0            # cm/s, per second
MAX_CURRENT = 1.0      # ampere, about 2.6 N, of which about half overcomes the friction
MAX_TRAVEL = 110.0     # cm in one direction, longer than the rail
STILL_TIME = 0.4       # the cart is stuck when it has moved less than
STILL_DISTANCE = 0.2   # this many cm in this many seconds
START_TIME = 1.0       # seconds the cart gets to start moving, before that is checked
BACK_OFF = 3.0         # cm away from the end, before touching it a second time
MAX_RETRIES = 3        # times the switch may trigger again while the cart leaves it
USED_SHARE = 0.8       # share of the rail to use, the rest is for stopping
WATCHDOG = 0.1         # seconds without contact before the ODrive turns the motor off


def has_errors(odrv, axis):
    return bool(odrv.error or axis.error or axis.motor.error or axis.encoder.error
                or axis.controller.error)


def position(axis):
    return axis.encoder.pos_estimate * CM_PER_TURN


def wait(axis, seconds):
    end = time.monotonic() + seconds
    while time.monotonic() < end:
        axis.watchdog_feed()
        time.sleep(0.01)


def restart_motor(axis):
    """Turn the motor off and on, so that it stops pushing and starts without old torque."""
    axis.controller.input_vel = 0
    axis.requested_state = AXIS_STATE_IDLE
    wait(axis, 0.5)
    axis.requested_state = AXIS_STATE_CLOSED_LOOP_CONTROL
    wait(axis, 0.2)


def stopped_by_switch(axis, direction):
    """True if the switch at the end we drive towards, and nothing else, gave an error."""
    expected = AXIS_ERROR_MAX_ENDSTOP_PRESSED if direction > 0 else AXIS_ERROR_MIN_ENDSTOP_PRESSED
    return (axis.error == expected
            and not (axis.motor.error or axis.encoder.error or axis.controller.error))


def drive(odrv, axis, direction, distance=None, speed=SPEED):
    """Drive until the cart has gone a distance, or until the end switch if none is given.

    Returns the position in cm where that happened.
    """
    start = position(axis)
    start_time = time.monotonic()
    history = [(start_time, start)]
    retries = 0
    axis.controller.input_vel = direction * speed / CM_PER_TURN
    while True:
        axis.watchdog_feed()
        now = position(axis)
        if axis.current_state != AXIS_STATE_CLOSED_LOOP_CONTROL:
            if distance is None and stopped_by_switch(axis, direction):
                odrv.clear_errors()  # the switch is still pressed, but the motor can run again
                break
            # The switch can open and close once more while the cart moves away from it.
            if distance is not None and stopped_by_switch(axis, -direction) and retries < MAX_RETRIES:
                retries += 1
                print(f"  switch triggered again at {now:+.2f} cm, continuing", flush=True)
                odrv.clear_errors()
                restart_motor(axis)
                axis.controller.input_vel = direction * speed / CM_PER_TURN
                start_time = time.monotonic()
                history = [(start_time, position(axis))]
                continue
            sys.exit(f"Stopped at {now:+.2f} cm: the ODrive turned the motor off.")
        moved = direction * (now - start)
        if distance is not None and moved >= distance:
            break
        if distance is not None and speed > SPEED and distance - moved < SLOW_DOWN:
            speed = SPEED
            axis.controller.input_vel = direction * speed / CM_PER_TURN
        if moved > MAX_TRAVEL:
            sys.exit("Stopped: the cart has gone further than the length of the rail.")

        history.append((time.monotonic(), now))
        while history[-1][0] - history[1][0] > STILL_TIME:
            history.pop(0)
        stood_still = (history[-1][0] - start_time > START_TIME
                       and abs(now - history[0][1]) < STILL_DISTANCE)
        if stood_still:
            if distance is None:
                sys.exit("Stopped: the cart stands still, but no end switch turned the motor off.")
            sys.exit("Stopped: the cart got stuck.")
    restart_motor(axis)
    return now


def find_end(odrv, axis, direction):
    """Touch the end switch twice. Returns both positions in cm."""
    first = drive(odrv, axis, direction)
    drive(odrv, axis, -direction, BACK_OFF)
    second = drive(odrv, axis, direction)
    drive(odrv, axis, -direction, BACK_OFF)
    return first, second


print("Looking for the ODrive...")
odrv = odrive.find_any(timeout=10)
axis = odrv.axis0  # the cart motor is connected to M0

if axis.current_state != AXIS_STATE_IDLE:
    sys.exit("Stopped: the motor is not idle. Is another program using it?")

if has_errors(odrv, axis):
    dump_errors(odrv)
    sys.exit("Stopped: the ODrive has errors.")

if not axis.motor.is_calibrated or not axis.encoder.is_ready:
    sys.exit("Stopped: the motor is not ready. Run find_index.py first.")

switches = (axis.max_endstop, axis.min_endstop)
if not all(switch.config.enabled for switch in switches):
    sys.exit("Stopped: the end switches are not turned on. Run configure.py.")
if any(switch.endstop_state for switch in switches):
    sys.exit("Stopped: an end switch is already pressed. Push the cart towards the middle.")

print("The cart MOVES to both ends of the rail, touches each switch twice, and goes to the middle.")
if input("Pendulum secured, cables free, and emergency stop within reach? Type yes to start: ") != "yes":
    sys.exit("Stopped: nothing was done.")

config = axis.controller.config
before = (config.control_mode, config.input_mode, config.vel_limit, config.vel_gain,
          config.vel_integrator_gain, config.vel_ramp_rate, axis.motor.config.torque_lim)
try:
    config.control_mode = CONTROL_MODE_VELOCITY_CONTROL
    config.input_mode = INPUT_MODE_VEL_RAMP
    config.vel_limit = SPEED_LIMIT / CM_PER_TURN
    config.vel_gain = 0.02            # Nm per turn/s
    config.vel_integrator_gain = 0.1  # Nm per turn
    config.vel_ramp_rate = RAMP / CM_PER_TURN
    axis.motor.config.torque_lim = MAX_CURRENT * axis.motor.config.torque_constant
    axis.controller.input_vel = 0

    axis.config.watchdog_timeout = WATCHDOG
    axis.watchdog_feed()
    axis.config.enable_watchdog = True
    restart_motor(axis)

    print("Driving to the end in the positive direction, towards the motor...", flush=True)
    positive = find_end(odrv, axis, 1)
    print(f"  at {positive[0]:+.2f} and {positive[1]:+.2f} cm", flush=True)

    print("Driving to the end in the negative direction...", flush=True)
    negative = find_end(odrv, axis, -1)
    print(f"  at {negative[0]:+.2f} and {negative[1]:+.2f} cm", flush=True)

    high, low = min(positive), max(negative)
    middle = (high + low) / 2
    if high - low < 4 * BACK_OFF:
        sys.exit("Stopped: the two ends are too close to each other. Is something in the way?")
    print("Driving to the middle...", flush=True)
    direction = 1 if middle > position(axis) else -1
    config.vel_limit = RETURN_LIMIT / CM_PER_TURN
    drive(odrv, axis, direction, abs(middle - position(axis)), RETURN_SPEED)
    print(f"  at {position(axis):+.2f} cm", flush=True)
finally:
    axis.requested_state = AXIS_STATE_IDLE  # also after Ctrl+C: motor off
    axis.controller.input_vel = 0
    axis.config.enable_watchdog = False
    (config.control_mode, config.input_mode, config.vel_limit, config.vel_gain,
     config.vel_integrator_gain, config.vel_ramp_rate, axis.motor.config.torque_lim) = before
    if has_errors(odrv, axis):
        dump_errors(odrv)

half = USED_SHARE * (high - low) / 2
print()
print(f"Length:      {high - low:.1f} cm of cart travel")
print(f"Middle:      {middle:+.2f} cm")
print(f"{100 * USED_SHARE:.0f}% of rail: {middle - half:+.1f} to {middle + half:+.1f} cm, "
      f"which leaves {(high - low) / 2 - half:.1f} cm at each end")
print("Done. The motor is off.")
