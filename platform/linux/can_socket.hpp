// CAN on Linux: moves messages, and knows nothing about the ODrive.
#pragma once

#include <string>

#include "core/can/can_frame.hpp"

class CanSocket {
public:
    // Opens a CAN interface such as "can0". scripts/setup-linux.sh must have
    // started it. Throws std::system_error on failure.
    explicit CanSocket(const std::string& interface);
    ~CanSocket();
    CanSocket(const CanSocket&) = delete;
    CanSocket& operator=(const CanSocket&) = delete;

    // Waits for the next message. Returns false if none arrives in time.
    // Throws std::system_error if CAN fails, such as when the adapter is unplugged.
    bool read(CanFrame& frame, int timeout_ms);

private:
    int fd_;
};
