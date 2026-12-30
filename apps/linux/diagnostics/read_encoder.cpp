// Prints the pendulum angle ten times per second. Stop with Ctrl+C.
//
// Usage: read_encoder [port] [zero]
//   port  serial port, default kEncoderPort in config/connections.hpp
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
        const std::string path = argc > 1 ? argv[1] : kEncoderPort;
        const int zero = argc > 2 ? std::stoi(argv[2]) : 0;
        if (zero < 0 || zero >= amt21::kCountsPerTurn) {
            throw std::invalid_argument("zero must be 0 to 16383");
        }

        SerialPort port(path);
        if (!port.set_low_latency()) {
            std::fprintf(stderr, "warning: no low latency mode, readings may be slow\n");
        }
        while (true) {
            const auto start = std::chrono::steady_clock::now();

            // Linux only: ask for the position and collect the reply.
            std::uint8_t reply[amt21::kReplySize];
            port.discard_input();
            port.write_byte(amt21::kPositionRequest);
            const bool received = port.read_exact(reply, sizeof reply, 20);
            const std::chrono::duration<double, std::milli> took =
                std::chrono::steady_clock::now() - start;

            // Shared code: work out what the reply means.
            if (!received) {
                std::printf("no reply\n");
            } else if (const auto counts = amt21::decode(reply[0], reply[1])) {
                const float angle =
                    amt21::counts_to_angle(*counts, static_cast<std::uint16_t>(zero), +1);
                std::printf("counts %5d   angle %8.2f deg   took %.2f ms\n", *counts,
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
