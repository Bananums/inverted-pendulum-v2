"""Configure the ODrive for the inverted pendulum, and save it on the ODrive.

Usage: venv/bin/python tools/odrive/configure.py
"""

import odrive
from fibre.libfibre import ObjectLostError  # comes with odrive

print("Looking for the ODrive...")
odrv = odrive.find_any(timeout=10)
axis = odrv.axis0  # the cart motor is connected to M0

# Brake resistor: turns the energy from a slowing motor into heat, instead of
# sending it back into the power supply.
odrv.config.brake_resistance = 2.0  # ohm
odrv.config.enable_brake_resistor = True

# Cart motor: Mitoot 5008, 335 KV
axis.motor.config.pole_pairs = 7  # 14 magnets
axis.motor.config.torque_constant = 8.27 / 335  # Nm per ampere, from the KV value
axis.motor.config.current_lim = 2.5  # ampere
axis.motor.config.calibration_current = 2.5  # ampere

# Motor encoder: AMT102-V
axis.encoder.config.cpr = 8192  # counts per turn

# CAN
odrv.can.config.baud_rate = 1000000  # bit/s, same as can_bitrate in scripts/setup-linux.sh

# How often each CAN message is sent, in ms. 0 is off.
axis.config.can.encoder_count_rate_ms = 2  # position, for the controller
axis.config.can.encoder_rate_ms = 2        # speed, once the motor is running
axis.config.can.iq_rate_ms = 5             # motor current, gives the actual torque
axis.config.can.bus_vi_rate_ms = 20        # supply voltage and current
axis.config.can.heartbeat_rate_ms = 20     # state and errors
odrv.axis1.config.can.encoder_rate_ms = 0  # M1 is not used

print(f"Supply voltage:   {odrv.vbus_voltage:.2f} V")
print(f"Brake resistor:   {odrv.config.enable_brake_resistor}, {odrv.config.brake_resistance} ohm")
print(f"Pole pairs:       {axis.motor.config.pole_pairs}")
print(f"Torque constant:  {axis.motor.config.torque_constant:.5f} Nm/A")
print(f"Current limit:    {axis.motor.config.current_lim} A, calibration {axis.motor.config.calibration_current} A")
print(f"Encoder:          {axis.encoder.config.cpr} counts per turn")
print(f"CAN speed:        {odrv.can.config.baud_rate} bit/s")
print(f"CAN count:        {axis.config.can.encoder_count_rate_ms} ms")
print(f"CAN pos/speed:    {axis.config.can.encoder_rate_ms} ms, M1 {odrv.axis1.config.can.encoder_rate_ms} ms")
print(f"CAN current:      {axis.config.can.iq_rate_ms} ms")
print(f"CAN supply:       {axis.config.can.bus_vi_rate_ms} ms")
print(f"CAN heartbeat:    {axis.config.can.heartbeat_rate_ms} ms")

# Save. This restarts the ODrive, so losing contact with it means that it worked.
try:
    saved = odrv.save_configuration()
except ObjectLostError:
    saved = True

if saved:
    print("Saved, and the ODrive is restarting.")
    print("Now run scripts/setup-linux.sh, then tools/odrive/get_configuration.py")
else:
    print("NOT saved. Is the motor running?")
