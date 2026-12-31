// Prints the motor position ten times per second. Stop with Ctrl+C.
//
// Usage: read_motor

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <exception>

#include "apps/linux/config/connections.hpp"
#include "core/can/can_frame.hpp"
#include "core/odrive/odrive_can.hpp"
#include "platform/linux/can_socket.hpp"

int main() {
    using Clock = std::chrono::steady_clock;
    try {
        CanSocket can;
        if (can.Open(config::kCanInterface) != CanSocket::CanStatus::kOk) {
            std::perror("cannot open CAN");
            return 1;
        }
        auto next_print = Clock::now();
        while (true) {
            // Linux only: wait for the next message.
            CanFrame frame;
            const CanSocket::CanStatus status = can.Read(frame, 1000);
            if (status == CanSocket::CanStatus::kError) {
                std::perror("lost contact with CAN");
                return 1;
            }
            if (status == CanSocket::CanStatus::kTimeout) {
                std::printf("no messages\n");
                std::fflush(stdout);
                continue;
            }

            // Shared code: work out what it means. Other messages are skipped.
            std::int32_t count = 0;
            if (odrive::DecodeEncoderCount(frame, config::kMotorNode, count) != odrive::Status::kOk) {
                continue;
            }

            // The position arrives every 2 ms, which is too fast to read.
            if (Clock::now() < next_print) continue;
            next_print = Clock::now() + std::chrono::milliseconds(100);
            std::printf("counts %7d   turns %8.3f\n", count, odrive::CountsToTurns(count));
            std::fflush(stdout);
        }
    } catch (const std::exception& error) {
        std::fprintf(stderr, "error: %s\n", error.what());
        return 1;
    }
}
