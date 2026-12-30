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
    std::uint16_t count = 1;
    check(amt21::Decode(0xAB, 0x61, count) == amt21::Status::kOk, "valid reply is accepted");
    check(count == 0x21AB, "valid reply is decoded");
    check(amt21::Decode(0x00, 0xC0, count) == amt21::Status::kOk, "position 0 is accepted");
    check(count == 0, "position 0 is decoded");

    count = 123;
    check(amt21::Decode(0x00, 0x00, count) == amt21::Status::kChecksumFailed,
          "all zeros is rejected");

    // Changing any single bit must be detected.
    for (int bit = 0; bit < 16; ++bit) {
        const int word = 0x61AB ^ (1 << bit);
        check(amt21::Decode(static_cast<std::uint8_t>(word & 0xFF),
                            static_cast<std::uint8_t>(word >> 8),
                            count) == amt21::Status::kChecksumFailed,
              "single flipped bit is rejected");
    }
    check(count == 123, "a rejected reply does not change the count");

    const float pi = 3.14159265f;
    check(near(amt21::CountsToAngle(4096, 0, +1), pi / 2), "quarter turn");
    check(near(amt21::CountsToAngle(4096, 0, -1), -pi / 2), "sign flips direction");
    check(near(amt21::CountsToAngle(500, 500, +1), 0.0f), "zero offset");
    check(near(amt21::CountsToAngle(8192, 0, +1), -pi), "half turn is -pi");
    check(near(amt21::CountsToAngle(8192, 0, -1), -pi), "half turn is -pi when reversed");
    // Passing from 16383 to 0 is a small step, not a full turn.
    check(near(amt21::CountsToAngle(1, 16383, +1), 2 * 2 * pi / 16384), "wraps upwards");
    check(near(amt21::CountsToAngle(16383, 1, +1), -2 * 2 * pi / 16384), "wraps downwards");

    if (failures == 0) std::printf("all tests passed\n");
    return failures == 0 ? 0 : 1;
}
