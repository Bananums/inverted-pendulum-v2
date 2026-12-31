#include "platform/linux/can_socket.hpp"

#include <algorithm>
#include <cerrno>
#include <system_error>

#include <linux/can.h>
#include <linux/can/raw.h>
#include <net/if.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

CanSocket::~CanSocket() { close(fd_); }

CanSocket::CanStatus CanSocket::Open(const char* interface){
    fd_ = socket(PF_CAN, SOCK_RAW | SOCK_NONBLOCK | SOCK_CLOEXEC, CAN_RAW);
    if (fd_ < 0) {
        return CanStatus::kError;
    }

    // Connect the socket to one interface, which Linux knows by number.
    sockaddr_can address{};
    address.can_family = AF_CAN;
    address.can_ifindex = static_cast<int>(if_nametoindex(interface));
    if (address.can_ifindex == 0 ||
        bind(fd_, reinterpret_cast<const sockaddr*>(&address), sizeof address) != 0) {
        return CanStatus::kError;
    }

    return CanStatus::kOk;
}

CanSocket::CanStatus CanSocket::Read(CanFrame& frame, int timeout_ms) {
    if (fd_ < 0) {
        return CanStatus::kError;
    }

    pollfd waiter{fd_, POLLIN, 0};
    const int ready = poll(&waiter, 1, timeout_ms);  // sleep until a message arrives
    if (ready == 0 || (ready < 0 && errno == EINTR)){
        return CanStatus::kTimeout;
    };

    if (ready < 0){
        return CanStatus::kError;
    }

    can_frame raw{};  // Linux's own version of a CAN message
    if (::read(fd_, &raw, sizeof raw) != static_cast<ssize_t>(sizeof raw)) {
        if (errno == EAGAIN || errno == EINTR){
            return CanStatus::kTimeout;
        };

        return CanStatus::kError;
    }

    frame.id = raw.can_id & CAN_EFF_MASK;  // remove Linux's flag bits
    frame.size = raw.can_dlc;
    std::copy(raw.data, raw.data + 8, frame.data.begin());
    return CanStatus::kOk;
}

CanSocket::CanStatus CanSocket::Write(const CanFrame& frame) {
    can_frame raw{};
    raw.can_id = frame.id;
    raw.can_dlc = frame.size;
    std::copy(frame.data.begin(), frame.data.end(), raw.data);
    if (::write(fd_, &raw, sizeof raw) != static_cast<ssize_t>(sizeof raw)) {
        return CanStatus::kError;
    }
    return CanStatus::kOk;
}
