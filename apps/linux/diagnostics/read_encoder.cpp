// Prints the pendulum angle ten times per second. Stop with Ctrl+C.
//
// Usage: read_encoder [port] [zero]
//   port  serial port, default config::kEncoderPort in config/connections.hpp
//   zero  the count that should read as 0 degrees, default 0

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <stdexcept>
#include <string>
#include <thread>

#include "apps/linux/config/connections.hpp"
#include "core/pendulum_encoder/amt21.hpp"
#include "platform/linux/serial_port.hpp"

int main(int argc, char** argv) {
    try {
        const std::string path = argc > 1 ? argv[1] : config::kEncoderPort;
        const int zero = argc > 2 ? std::stoi(argv[2]) : 0;
        if (zero < 0 || zero >= amt21::kCountsPerTurn) {
            throw std::invalid_argument("zero must be 0 to 16383");
        }

        SerialPort port;
        if (port.Open(path.c_str()) != SerialStatus::kOk) {
            std::perror("cannot open the pendulum encoder");
            return 1;
        }
        if (port.SetLowLatency() != SerialStatus::kOk) {
            std::fprintf(stderr, "warning: no low latency mode, readings may be slow\n");
        }
        while (true) {
            const auto start = std::chrono::steady_clock::now();

            // Linux only: ask for the position and collect the reply.
            std::uint8_t reply[amt21::kReplySize];
            if (port.DiscardInput() != SerialStatus::kOk ||
                port.WriteByte(amt21::kPositionRequest) != SerialStatus::kOk) {
                throw std::runtime_error("lost contact with the encoder adapter");
            }
            const SerialStatus status = port.ReadExact(reply, sizeof reply, 20);
            if (status == SerialStatus::kError) {
                throw std::runtime_error("lost contact with the encoder adapter");
            }
            const bool received = status == SerialStatus::kOk;
            const std::chrono::duration<double, std::milli> took =
                std::chrono::steady_clock::now() - start;

            // Shared code: work out what the reply means.
            std::uint16_t count = 0;
            if (!received) {
                std::printf("no reply\n");
            } else if (amt21::Decode(reply[0], reply[1], count) == amt21::Status::kOk) {
                const float angle =
                    amt21::CountsToAngle(count, static_cast<std::uint16_t>(zero), +1);
                std::printf("counts %5d   angle %8.2f deg   took %.2f ms\n", count,
                            angle * 180.0f / 3.14159265f, took.count());
            } else {
                std::printf("bad check bits: %02x %02x\n", reply[0], reply[1]);
            }
            std::fflush(stdout);
            std::this_thread::sleep_until(start + std::chrono::milliseconds(100));
        }
    } catch (const std::exception& error) {
        std::fprintf(stderr, "error: %s\n", error.what());
        return 1;
    }
}
