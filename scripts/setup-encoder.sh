#!/usr/bin/env bash
# Prepare the pendulum encoder's USB-RS485 converter for use.
# Nothing here is permanent: it resets on reboot or when the converter is replugged.
#
# Usage: ./scripts/setup-encoder.sh [port]    (default: /dev/ttyUSB0)
set -euo pipefail

port="$(readlink -f "${1:-/dev/ttyUSB0}")"
timer="/sys/bus/usb-serial/devices/$(basename "$port")/latency_timer"

if [[ ! -c "$port" ]]; then
    echo "No serial device at $port. Is the converter plugged in?" >&2
    exit 1
fi
if [[ ! -e "$timer" ]]; then
    echo "$port has no latency timer, so it is not an FTDI converter." >&2
    exit 1
fi

sudo chmod 666 "$port"                     # let any user read and write the port
echo 1 | sudo tee "$timer" > /dev/null     # 1 ms instead of 16 ms: ~800 reads/s, not ~60

echo "$port ready: mode $(stat -c %a "$port"), latency $(cat "$timer") ms"
