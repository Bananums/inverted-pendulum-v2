#!/usr/bin/env bash
# Prepare the pendulum's USB devices. Asks for sudo password.
# Run after each boot, and after replugging a device, since it resets.
# Do not run it while the controller is running, since it will restart the CAN bus.
#
# The motor encoder is not listed here. It is connected to the ODrive, which
# sends its readings over CAN.
set -euo pipefail

# Same name as kEncoderPort in apps/linux/config/connections.hpp
pendulum_encoder=/dev/serial/by-id/usb-FTDI_FT232R_USB_UART_AB0OHKSV-if00-port0

# Same name as kCanInterface in apps/linux/config/connections.hpp
can=can0
can_bitrate=1000000    # same as baud_rate in tools/odrive/configure.py

# Same name as CAMERA in apps/dashboard/server.py
camera=/dev/v4l/by-id/usb-046d_HD_Pro_Webcam_C920_299536AF-video-index0

odrive=/dev/serial/by-id/usb-ODrive_Robotics_ODrive_3.6_CDC_Interface_207B39565841-if00

# --- Pendulum encoder: required ---
if [[ ! -e "$pendulum_encoder" ]]; then
    echo "Pendulum encoder: adapter not found. Is it plugged in?" >&2
    exit 1
fi
sudo chmod 666 "$pendulum_encoder"
echo "Pendulum encoder: ready"

# --- CAN adapter: required, connects the PC to the ODrive ---
if [[ ! -e "/sys/class/net/$can" ]]; then
    echo "CAN adapter: $can not found. Is the CANable plugged in?" >&2
    exit 1
fi
sudo ip link set "$can" down    # the bitrate can only be changed while it is down
sudo ip link set "$can" up type can bitrate "$can_bitrate"
echo "CAN adapter: ready, $can at $can_bitrate bit/s"

# --- Camera: optional, only used by the dashboard ---
if [[ -e "$camera" ]]; then
    sudo chmod 666 "$camera"
    echo "Camera: ready"
else
    echo "Camera: not connected. Only needed for the dashboard."
fi

# --- ODrive USB: optional, only used to configure the ODrive ---
if [[ -e "$odrive" ]]; then
    # odrivetool uses the USB device itself, not its serial port, so look that up.
    usb="$(readlink -f "/sys/class/tty/$(basename "$(readlink -f "$odrive")")/device/..")"
    sudo chmod 666 "$(printf '/dev/bus/usb/%03d/%03d' "$(<"$usb/busnum")" "$(<"$usb/devnum")")"
    echo "ODrive USB: ready"
else
    echo "ODrive USB: not connected. Only needed for configuring the ODrive."
fi
