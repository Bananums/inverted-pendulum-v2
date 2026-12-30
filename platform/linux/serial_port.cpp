#include "platform/linux/serial_port.hpp"

#include <cerrno>
#include <chrono>
#include <thread>

#include <fcntl.h>
#include <linux/serial.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

SerialPort::~SerialPort() {
    if (fd_ >= 0) close(fd_);
}

SerialStatus SerialPort::Open(const char* path) {
    if (fd_ >= 0) {  // already open
        errno = EBUSY;
        return SerialStatus::kError;
    }
    const int fd = ::open(path, O_RDWR | O_NOCTTY | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) return SerialStatus::kError;

    termios settings{};
    bool ok = tcgetattr(fd, &settings) == 0;
    if (ok) {
        cfmakeraw(&settings);  // plain bytes: 8 data bits, no parity, no text handling
        settings.c_cflag |= CLOCAL | CREAD;
        settings.c_cflag &= ~(CSTOPB | CRTSCTS);  // one stop bit, no flow control
        cfsetispeed(&settings, B115200);
        cfsetospeed(&settings, B115200);
        ok = tcsetattr(fd, TCSANOW, &settings) == 0;
    }
    if (!ok) {
        const int reason = errno;  // close() may change it
        close(fd);
        errno = reason;
        return SerialStatus::kError;
    }
    fd_ = fd;
    return SerialStatus::kOk;
}

SerialStatus SerialPort::SetLowLatency() {
    serial_struct settings{};
    if (ioctl(fd_, TIOCGSERIAL, &settings) != 0) return SerialStatus::kError;
    settings.flags |= ASYNC_LOW_LATENCY;
    if (ioctl(fd_, TIOCSSERIAL, &settings) != 0) return SerialStatus::kError;

    // Read it back, since a driver may ignore the request.
    if (ioctl(fd_, TIOCGSERIAL, &settings) != 0) return SerialStatus::kError;
    if ((settings.flags & ASYNC_LOW_LATENCY) == 0) return SerialStatus::kError;

    // An FTDI adapter holds back all data for up to 256 ms after the change, until its 8-bit
    // timer has run all the way round. Replies in that time would arrive too late.
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    return SerialStatus::kOk;
}

SerialStatus SerialPort::DiscardInput() {
    return tcflush(fd_, TCIFLUSH) == 0 ? SerialStatus::kOk : SerialStatus::kError;
}

SerialStatus SerialPort::WriteByte(std::uint8_t byte) {
    return write(fd_, &byte, 1) == 1 ? SerialStatus::kOk : SerialStatus::kError;
}

SerialStatus SerialPort::ReadExact(std::uint8_t* data, std::size_t size, int timeout_ms) {
    using Clock = std::chrono::steady_clock;
    const auto deadline = Clock::now() + std::chrono::milliseconds(timeout_ms);

    // The bytes may arrive one at a time, so keep reading until we have them all.
    std::size_t received = 0;
    while (received < size) {
        const auto left =
            std::chrono::ceil<std::chrono::milliseconds>(deadline - Clock::now()).count();
        if (left <= 0) return SerialStatus::kTimeout;

        pollfd waiter{fd_, POLLIN, 0};
        const int ready = poll(&waiter, 1, static_cast<int>(left));  // sleep until data arrives
        if (ready < 0 && errno != EINTR) return SerialStatus::kError;
        if (ready <= 0) continue;  // the time is checked again above

        const ssize_t n = read(fd_, data + received, size - received);
        if (n > 0) {
            received += static_cast<std::size_t>(n);
        } else if (n == 0) {  // disconnected
            errno = EIO;
            return SerialStatus::kError;
        } else if (errno != EAGAIN && errno != EINTR) {
            return SerialStatus::kError;
        }
    }
    return SerialStatus::kOk;
}
