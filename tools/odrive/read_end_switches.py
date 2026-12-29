# Shows the signals from the two end switches, and prints a line each time one of
# them changes. Only reads: the motor stays off and nothing is saved.
# Stop with Ctrl+C.

import time

import odrive

SWITCH_1_GPIO = 7  # motor end
SWITCH_2_GPIO = 8  # roller end

print("Looking for the ODrive...")
odrv = odrive.find_any(timeout=10)

print("Press the switches one at a time. Stop with Ctrl+C.")
start = time.monotonic()
previous = None
try:
    while True:
        states = odrv.get_gpio_states()
        current = ((states >> SWITCH_1_GPIO) & 1, (states >> SWITCH_2_GPIO) & 1)
        if current != previous:
            print(f"{time.monotonic() - start:6.2f} s   switch 1: {current[0]}   switch 2: {current[1]}", flush=True)
            previous = current
        time.sleep(0.005)
except KeyboardInterrupt:
    print("Stopped.")
