#pragma once

// The encoder's USB adapter, by serial number, so it is found whichever ttyUSB
// number it gets. With another adapter, look up its name in /dev/serial/by-id/.
// scripts/setup-linux.sh uses the same name.
constexpr const char* kEncoderPort =
    "/dev/serial/by-id/usb-FTDI_FT232R_USB_UART_AB0OHKSV-if00-port0";
