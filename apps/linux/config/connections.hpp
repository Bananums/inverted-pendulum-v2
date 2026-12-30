// How this PC is connected to the machine.
#ifndef APPS_LINUX_CONFIG_CONNECTIONS_HPP_
#define APPS_LINUX_CONFIG_CONNECTIONS_HPP_

#include <cstdint>

namespace config {
// The pendulum encoder's USB adapter, by serial number, so it is found whichever ttyUSB
// number it gets. With another adapter, look up its name in /dev/serial/by-id/.
// scripts/setup-linux.sh uses the same name.
constexpr const char* kEncoderPort =
    "/dev/serial/by-id/usb-FTDI_FT232R_USB_UART_AB0OHKSV-if00-port0";

// The CAN adapter to the ODrive. scripts/setup-linux.sh starts it, with the same name.
constexpr const char* kCanInterface = "can0";

// The cart motor's address on CAN: M0 on the ODrive.
constexpr std::uint32_t kMotorNode = 0;

} // namespace config

#endif  // APPS_LINUX_CONFIG_CONNECTIONS_HPP_
