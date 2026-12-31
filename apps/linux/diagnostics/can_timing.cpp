// Measures how evenly the ODrive's messages arrive over CAN.
//
// Usage: can_timing [seconds]    default 50

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <stdexcept>
#include <string>
#include <vector>

#include "apps/linux/config/connections.hpp"
#include "core/can/can_frame.hpp"
#include "core/odrive/odrive_can.hpp"
#include "platform/linux/can_socket.hpp"

using Clock = std::chrono::steady_clock;

struct Message {
    const char* name;
    std::uint32_t type;
    double period_ms;  // same as in tools/odrive/configure.py
    int received = 0;
    int lost = 0;  // gaps so long that a message is probably missing
    Clock::time_point last{};
    std::vector<double> gaps{};  // time between messages, in ms
};

static double at(const std::vector<double>& sorted, double share) {
    return sorted[static_cast<std::size_t>(share * static_cast<double>(sorted.size() - 1))];
}

int main(int argc, char** argv) {
    try {
        const int seconds = argc > 1 ? std::stoi(argv[1]) : 50;
        if (seconds < 1) throw std::invalid_argument("seconds must be at least 1");

        Message messages[] = {
            {"encoder count", odrive::kEncoderCount, 2},
            {"position and speed", odrive::kEncoderEstimates, 2},
            {"motor current", odrive::kMotorCurrent, 5},
            {"supply", odrive::kBusVoltageCurrent, 20},
            {"heartbeat", odrive::kHeartbeat, 20},
        };
        for (Message& message : messages) {
            message.gaps.reserve(static_cast<std::size_t>(seconds * 1000 / message.period_ms * 1.1));
        }

        CanSocket can;
        if (can.Open(config::kCanInterface) != CanSocket::CanStatus::kOk) {
            std::perror("cannot open CAN");
            return 1;
        }
        const auto end = Clock::now() + std::chrono::seconds(seconds);
        while (Clock::now() < end) {
            CanFrame frame;
            const CanSocket::CanStatus status = can.Read(frame, 100);
            if (status == CanSocket::CanStatus::kError) {
                std::perror("lost contact with CAN");
                return 1;
            }
            if (status == CanSocket::CanStatus::kTimeout) continue;
            const auto now = Clock::now();

            for (Message& message : messages) {
                if (frame.id != odrive::can_id(config::kMotorNode, message.type)) continue;
                if (message.received > 0) {
                    const std::chrono::duration<double, std::milli> gap = now - message.last;
                    message.gaps.push_back(gap.count());
                    // Normal variation is up to 1.5 periods, and a lost message gives about 2.
                    if (gap.count() > 1.75 * message.period_ms) ++message.lost;
                }
                ++message.received;
                message.last = now;
            }
        }

        std::printf("%d seconds, time between messages in ms\n\n", seconds);
        std::printf("%-20s %8s %8s %8s %8s %8s %8s %6s\n", "message", "expected", "received",
                    "min", "median", "99.9%", "max", "lost");
        for (Message& message : messages) {
            if (message.gaps.empty()) {
                std::printf("%-20s %8.0f %8d   not received\n", message.name, message.period_ms,
                            message.received);
                continue;
            }
            std::sort(message.gaps.begin(), message.gaps.end());
            std::printf("%-20s %8.0f %8d %8.2f %8.2f %8.2f %8.2f %6d\n", message.name,
                        message.period_ms, message.received, message.gaps.front(),
                        at(message.gaps, 0.5), at(message.gaps, 0.999), message.gaps.back(),
                        message.lost);
        }
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "error: %s\n", error.what());
        return 1;
    }
}
