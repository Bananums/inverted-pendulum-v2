// Measures how evenly the encoder can be read in a 200 Hz loop.
//
// Usage: encoder_timing [cycles]    default 10000, which takes 50 seconds

#include <algorithm>
#include <chrono>
#include <cstddef>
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

static double ms(Clock::duration d) {
    return std::chrono::duration<double, std::milli>(d).count();
}

static void print_row(const char* name, std::vector<double> values) {
    if (values.empty()) return;
    std::sort(values.begin(), values.end());
    const auto at = [&](double share) {
        return values[static_cast<std::size_t>(share * static_cast<double>(values.size() - 1))];
    };
    std::printf("%-22s %8.2f %8.2f %8.2f %8.2f\n", name, at(0.5), at(0.99), at(0.999), at(1.0));
}

int main(int argc, char** argv) {
    try {
        const int cycles = argc > 1 ? std::stoi(argv[1]) : 10000;
        if (cycles < 1) throw std::invalid_argument("cycles must be at least 1");

        SerialPort port;
        if (port.Open(config::kEncoderPort) != SerialStatus::kOk) {
            std::perror("cannot open the pendulum encoder");
            return 1;
        }
        if (port.SetLowLatency() != SerialStatus::kOk) std::printf("warning: no low latency mode\n");

        std::vector<double> wake_late, read_time, finished;
        wake_late.reserve(cycles);
        read_time.reserve(cycles);
        finished.reserve(cycles);
        int missed = 0, corrupt = 0, overruns = 0;

        auto cycle_start = Clock::now() + kPeriod;
        for (int i = 0; i < cycles; ++i) {
            std::this_thread::sleep_until(cycle_start);
            const auto woke = Clock::now();

            std::uint8_t reply[amt21::kReplySize];
            // Drop a late reply to an earlier request, and then ask again.
            if (port.DiscardInput() != SerialStatus::kOk ||
                port.WriteByte(amt21::kPositionRequest) != SerialStatus::kOk) {
                throw std::runtime_error("lost contact with the encoder adapter");
            }
            const SerialStatus status = port.ReadExact(reply, sizeof reply, kReadDeadlineMs);
            if (status == SerialStatus::kError) {
                throw std::runtime_error("lost contact with the encoder adapter");
            }
            const bool received = status == SerialStatus::kOk;
            const auto done = Clock::now();

            wake_late.push_back(ms(woke - cycle_start));
            finished.push_back(ms(done - cycle_start));
            if (!received) {
                ++missed;
            } else {
                read_time.push_back(ms(done - woke));
                std::uint16_t count = 0;
                if (amt21::Decode(reply[0], reply[1], count) != amt21::Status::kOk) ++corrupt;
            }

            // Keep to the fixed schedule. Skip cycles that have already passed.
            cycle_start += kPeriod;
            if (done >= cycle_start) {
                ++overruns;
                while (cycle_start <= done) cycle_start += kPeriod;
            }
        }

        std::printf("%d cycles at 200 Hz, %d ms read deadline\n\n", cycles, kReadDeadlineMs);
        std::printf("%-22s %8s %8s %8s %8s\n", "milliseconds", "median", "99%", "99.9%", "max");
        print_row("woke up late by", wake_late);
        print_row("read took", read_time);
        print_row("done after cycle start", finished);
        std::printf("\nmissed deadline: %d   corrupt: %d   cycles over 5 ms: %d\n", missed, corrupt,
                    overruns);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "error: %s\n", error.what());
        return 1;
    }
}
