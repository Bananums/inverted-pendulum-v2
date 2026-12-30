// Serial port on Linux: moves bytes, and knows nothing about the encoder.
#ifndef PLATFORM_LINUX_SERIAL_PORT_HPP_
#define PLATFORM_LINUX_SERIAL_PORT_HPP_

#include <cstddef>
#include <cstdint>

enum class [[nodiscard]] SerialStatus {
    kOk,
    kTimeout,  // the bytes did not arrive in time
    kError,    // the port failed, such as when it is unplugged. Linux's reason is in errno
};

class SerialPort {
public:
    SerialPort() = default;
    ~SerialPort();  // closes the port
    SerialPort(const SerialPort&) = delete;
    SerialPort& operator=(const SerialPort&) = delete;

    // Opens the port at 115200 baud, 8N1. Call it once, before the other functions.
    SerialStatus Open(const char* path);

    // Asks the USB adapter to pass bytes on at once instead of collecting them first.
    // An FTDI adapter otherwise waits up to 16 ms. Gives kError if not supported.
    // Takes 0.3 seconds, so call it before the control loop starts.
    SerialStatus SetLowLatency();

    // Throws away received bytes that have not been read yet.
    SerialStatus DiscardInput();

    // Sends one byte.
    SerialStatus WriteByte(std::uint8_t byte);

    // Reads exactly `size` bytes, or gives kTimeout if they do not all arrive in time.
    SerialStatus ReadExact(std::uint8_t* data, std::size_t size, int timeout_ms);

private:
    int fd_ = -1;  // Linux's number for the open port, -1 when it is not open
};

#endif  // PLATFORM_LINUX_SERIAL_PORT_HPP_
