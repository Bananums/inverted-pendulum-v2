// CAN on Linux: moves messages, and knows nothing about the ODrive.
#ifndef PLATFORM_LINUX_CAN_SOCKET_HPP_
#define PLATFORM_LINUX_CAN_SOCKET_HPP_

#include <string>

#include "core/can/can_frame.hpp"

class CanSocket {
public:
    enum class CanStatus {
        kOk,
        kError,
        kTimeout
    };

    CanSocket() = default;
    ~CanSocket();
    CanSocket(const CanSocket&) = delete;
    CanSocket& operator=(const CanSocket&) = delete;

    // Opens a CAN interface such as "can0". scripts/setup-linux.sh must have
    // started it.
    CanStatus Open(const char* interface);

    // Waits for the next message. Returns false if none arrives in time.
    // Throws std::system_error if CAN fails, such as when the adapter is unplugged.
    CanStatus Read(CanFrame& frame, int timeout_ms);

    // Hands a message to Linux for sending. That does not prove that anyone received it.
    // Throws std::system_error if Linux does not accept it.
    CanStatus Write(const CanFrame& frame);

private:
    int fd_{-1}; //file descriptor
};

#endif  // PLATFORM_LINUX_CAN_SOCKET_HPP_
