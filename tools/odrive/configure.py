"""Configure the ODrive for the inverted pendulum, and save it on the ODrive.

Usage: venv/bin/python tools/odrive/configure.py
"""

import math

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
# Measured with measure_motor.py. The KV value gives 8.27 / 335 = 0.0247.
# To be checked against the force on the cart, and updated if needed.
axis.motor.config.torque_constant = 0.0268  # Nm per ampere
axis.motor.config.current_lim = 2.5  # ampere
axis.motor.config.calibration_current = 2.5  # ampere

# Motor windings, the averages from measure_windings.py
axis.motor.config.phase_resistance = 0.1371  # ohm
axis.motor.config.phase_inductance = 30.36e-6  # henry
axis.motor.config.pre_calibrated = True  # use these values after a restart

# Motor encoder: AMT102-V
axis.encoder.config.cpr = 8192  # counts per turn
axis.encoder.config.use_index = True  # one pulse per turn, at a fixed place

# Index search: the motor turns slowly until the encoder sends the index pulse.
# The ODrive's own values are 10 A and 40 rad/s, too much for this motor.
axis.config.calibration_lockin.current = 2.5  # ampere
axis.config.calibration_lockin.vel = 4 * math.pi  # electrical rad/s, 0.29 turns/s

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
print(f"Windings:         {axis.motor.config.phase_resistance:.4f} ohm, {axis.motor.config.phase_inductance * 1e6:.2f} uH")
print(f"Encoder:          {axis.encoder.config.cpr} counts per turn")
print(f"Encoder index:    {axis.encoder.config.use_index}")
print(f"Index search:     {axis.config.calibration_lockin.current} A, {axis.config.calibration_lockin.vel:.2f} rad/s electrical")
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
