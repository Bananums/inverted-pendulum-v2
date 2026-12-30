// Records the pendulum encoder 200 times per second, and stores the counts as .csv.
// The motor is not used.
//
// Usage: record_pendulum <file> [seconds]    default 60

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "apps/linux/config/connections.hpp"
#include "core/pendulum_encoder/amt21.hpp"
#include "platform/linux/serial_port.hpp"

using Clock = std::chrono::steady_clock;

constexpr std::chrono::milliseconds kPeriod(5);  // 200 Hz
constexpr int kReadDeadlineMs = 3;

struct Sample {
    double time_s;
    int count;
};

int main(int argc, char** argv) {
    try {
        if (argc < 2) throw std::invalid_argument("give the file to store the samples in");
        const int seconds = argc > 2 ? std::stoi(argv[2]) : 60;
        if (seconds < 1) throw std::invalid_argument("seconds must be at least 1");

        // "x": stop instead of overwriting earlier data.
        std::FILE* file = std::fopen(argv[1], "wx");
        if (!file) throw std::runtime_error(std::string("cannot create ") + argv[1]);

        SerialPort port(kEncoderPort);
        if (!port.set_low_latency()) std::printf("warning: no low latency mode\n");
        std::printf("recording for %d s\n", seconds);

        const int cycles = seconds * 200;
        std::vector<Sample> samples;
        samples.reserve(cycles);
        const auto start = Clock::now();
        for (int i = 0; i < cycles; ++i) {
            std::this_thread::sleep_until(start + i * kPeriod);
            std::uint8_t reply[amt21::kReplySize];
            port.discard_input();  // drops a late reply to an earlier request
            const auto asked = Clock::now();
            port.write_byte(amt21::kPositionRequest);
            if (!port.read_exact(reply, sizeof reply, kReadDeadlineMs)) continue;
            if (const auto count = amt21::decode(reply[0], reply[1])) {
                samples.push_back({std::chrono::duration<double>(asked - start).count(), *count});
            }
        }

        std::fprintf(file, "# counts_per_turn: %d\ntime_s,count\n", amt21::kCountsPerTurn);
        for (const Sample& sample : samples) {
            std::fprintf(file, "%.5f,%d\n", sample.time_s, sample.count);
        }
        if (std::fclose(file) != 0) throw std::runtime_error("could not store the samples");
        std::printf("%zu samples stored in %s, %zu missing\n", samples.size(), argv[1],
                    cycles - samples.size());
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "error: %s\n", error.what());
        return 1;
    }
}
