#include "platform/linux/serial_port.hpp"

#include <cerrno>
#include <chrono>
#include <system_error>
#include <thread>

#include <fcntl.h>
#include <linux/serial.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

namespace {

[[noreturn]] void fail(int error, const std::string& what) {
    throw std::system_error(error, std::generic_category(), what);
}

}  // namespace

SerialPort::SerialPort(const std::string& path)
    : fd_(open(path.c_str(), O_RDWR | O_NOCTTY | O_NONBLOCK | O_CLOEXEC)) {
    if (fd_ < 0) fail(errno, "cannot open " + path);

    termios settings{};
    bool ok = tcgetattr(fd_, &settings) == 0;
    if (ok) {
        cfmakeraw(&settings);  // plain bytes: 8 data bits, no parity, no text handling
        settings.c_cflag |= CLOCAL | CREAD;
        settings.c_cflag &= ~(CSTOPB | CRTSCTS);  // one stop bit, no flow control
        cfsetispeed(&settings, B115200);
        cfsetospeed(&settings, B115200);
        ok = tcsetattr(fd_, TCSANOW, &settings) == 0;
    }
    if (!ok) {
        const int error = errno;
        close(fd_);
        fail(error, "cannot configure " + path);
    }
}

SerialPort::~SerialPort() { close(fd_); }

bool SerialPort::set_low_latency() {
    serial_struct settings{};
    if (ioctl(fd_, TIOCGSERIAL, &settings) != 0) return false;
    settings.flags |= ASYNC_LOW_LATENCY;
    if (ioctl(fd_, TIOCSSERIAL, &settings) != 0) return false;

    // Read it back, since a driver may ignore the request.
    if (ioctl(fd_, TIOCGSERIAL, &settings) != 0) return false;
    if ((settings.flags & ASYNC_LOW_LATENCY) == 0) return false;

    // An FTDI adapter holds back all data for up to 256 ms after the change, until its 8-bit
    // timer has run all the way round. Replies in that time would arrive too late.
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    return true;
}

void SerialPort::discard_input() {
    if (tcflush(fd_, TCIFLUSH) != 0) fail(errno, "serial flush failed");
}

void SerialPort::write_byte(std::uint8_t byte) {
    ssize_t n;
    do {
        n = write(fd_, &byte, 1);
    } while (n < 0 && errno == EINTR);
    if (n != 1) fail(n < 0 ? errno : EIO, "serial write failed");
}

bool SerialPort::read_exact(std::uint8_t* data, std::size_t size, int timeout_ms) {
    using Clock = std::chrono::steady_clock;
    const auto deadline = Clock::now() + std::chrono::milliseconds(timeout_ms);

    // The bytes may arrive one at a time, so keep reading until we have them all.
    std::size_t received = 0;
    while (received < size) {
        const auto left =
            std::chrono::ceil<std::chrono::milliseconds>(deadline - Clock::now()).count();
        if (left <= 0) return false;

        pollfd waiter{fd_, POLLIN, 0};
        const int ready = poll(&waiter, 1, static_cast<int>(left));  // sleep until data arrives
        if (ready < 0 && errno != EINTR) fail(errno, "serial poll failed");
        if (ready <= 0) continue;
        if ((waiter.revents & POLLIN) == 0) fail(EIO, "serial port disconnected");

        const ssize_t n = read(fd_, data + received, size - received);
        if (n > 0) {
            received += static_cast<std::size_t>(n);
        } else if (n == 0) {
            fail(EIO, "serial port disconnected");
        } else if (errno != EAGAIN && errno != EINTR) {
            fail(errno, "serial read failed");
        }
    }
    return true;
}
