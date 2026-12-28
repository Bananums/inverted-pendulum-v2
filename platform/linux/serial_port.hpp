// Serial port on Linux: moves bytes, and knows nothing about the encoder.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

class SerialPort {
public:
    // Opens the port at 115200 baud, 8N1. Throws std::system_error on failure.
    explicit SerialPort(const std::string& path);
    ~SerialPort();
    SerialPort(const SerialPort&) = delete;
    SerialPort& operator=(const SerialPort&) = delete;

    // Asks the USB adapter to pass bytes on at once instead of collecting them first.
    // An FTDI adapter otherwise waits up to 16 ms. Returns false if not supported.
    // Takes 0.3 seconds, so call it before the control loop starts.
    bool set_low_latency();

    // Throws away received bytes that have not been read yet.
    void discard_input();

    // Sends one byte. Throws std::system_error on failure.
    void write_byte(std::uint8_t byte);

    // Reads exactly `size` bytes. Returns false if they do not all arrive in time.
    // Throws std::system_error if the port fails, such as when it is unplugged.
    bool read_exact(std::uint8_t* data, std::size_t size, int timeout_ms);

private:
    int fd_;
};
