// Tests the shared encoder code. No hardware needed.
#include <cmath>
#include <cstdint>
#include <cstdio>

#include "core/pendulum_encoder/amt21.hpp"

static int failures = 0;

static void check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAILED: %s\n", what);
        ++failures;
    }
}

static bool near(float a, float b) { return std::fabs(a - b) < 1e-5f; }

int main() {
    // 0x61AB is position 0x21AB plus check bits. The low byte arrives first.
    check(amt21::decode(0xAB, 0x61) == 0x21AB, "valid reply is decoded");
    check(amt21::decode(0x00, 0xC0) == 0, "position 0 is decoded");
    check(!amt21::decode(0x00, 0x00), "all zeros is rejected");

    // Changing any single bit must be detected.
    for (int bit = 0; bit < 16; ++bit) {
        const int word = 0x61AB ^ (1 << bit);
        check(!amt21::decode(static_cast<std::uint8_t>(word & 0xFF),
                             static_cast<std::uint8_t>(word >> 8)),
              "single flipped bit is rejected");
    }

    const float pi = 3.14159265f;
    check(near(amt21::counts_to_angle(4096, 0, +1), pi / 2), "quarter turn");
    check(near(amt21::counts_to_angle(4096, 0, -1), -pi / 2), "sign flips direction");
    check(near(amt21::counts_to_angle(500, 500, +1), 0.0f), "zero offset");
    check(near(amt21::counts_to_angle(8192, 0, +1), -pi), "half turn is -pi");
    check(near(amt21::counts_to_angle(8192, 0, -1), -pi), "half turn is -pi when reversed");
    // Passing from 16383 to 0 is a small step, not a full turn.
    check(near(amt21::counts_to_angle(1, 16383, +1), 2 * 2 * pi / 16384), "wraps upwards");
    check(near(amt21::counts_to_angle(16383, 1, +1), -2 * 2 * pi / 16384), "wraps downwards");

    if (failures == 0) std::printf("all tests passed\n");
    return failures == 0 ? 0 : 1;
}
