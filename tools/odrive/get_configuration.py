"""Show the ODrive's settings and errors. Changes nothing.

Usage: venv/bin/python tools/odrive/get_configuration.py
"""

import odrive
from odrive.utils import dump_errors

print("Looking for the ODrive...")
odrv = odrive.find_any(timeout=10)
axis = odrv.axis0  # the cart motor is connected to M0

print(f"Supply voltage:   {odrv.vbus_voltage:.2f} V")
print(f"Brake resistor:   {odrv.config.enable_brake_resistor}, {odrv.config.brake_resistance} ohm")
print(f"Pole pairs:       {axis.motor.config.pole_pairs}")
print(f"Torque constant:  {axis.motor.config.torque_constant:.5f} Nm/A")
print(f"Current limit:    {axis.motor.config.current_lim} A, calibration {axis.motor.config.calibration_current} A")
print(f"Windings:         {axis.motor.config.phase_resistance:.4f} ohm, {axis.motor.config.phase_inductance * 1e6:.2f} uH")
print(f"Encoder:          {axis.encoder.config.cpr} counts per turn")
print(f"Encoder index:    {axis.encoder.config.use_index}")
print(f"Index search:     {axis.config.calibration_lockin.current} A, {axis.config.calibration_lockin.vel:.2f} rad/s electrical")
print(f"Saved results:    motor {axis.motor.config.pre_calibrated}, encoder {axis.encoder.config.pre_calibrated}")
print(f"CAN speed:        {odrv.can.config.baud_rate} bit/s")
print(f"CAN count:        {axis.config.can.encoder_count_rate_ms} ms")
print(f"CAN pos/speed:    {axis.config.can.encoder_rate_ms} ms, M1 {odrv.axis1.config.can.encoder_rate_ms} ms")
print(f"CAN current:      {axis.config.can.iq_rate_ms} ms")
print(f"CAN supply:       {axis.config.can.bus_vi_rate_ms} ms")
print(f"CAN heartbeat:    {axis.config.can.heartbeat_rate_ms} ms")

print()
dump_errors(odrv)
