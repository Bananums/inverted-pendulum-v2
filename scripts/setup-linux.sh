#!/usr/bin/env bash
# Let any user on this PC open the pendulum encoder's port.
# Run after each boot, and after replugging the adapter, since it resets.
# Asks for your sudo password.
set -euo pipefail

# Same name as kEncoderPort in apps/linux/encoder_port.hpp
encoder=/dev/serial/by-id/usb-FTDI_FT232R_USB_UART_AB0OHKSV-if00-port0

if [[ ! -e "$encoder" ]]; then
    echo "Encoder adapter not found. Is it plugged in?" >&2
    exit 1
fi

sudo chmod 666 "$encoder"
echo "Encoder ready: $(readlink -f "$encoder")"
