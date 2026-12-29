// Tests directions and units of the machine. No hardware needed.
#include <cmath>
#include <cstdint>
#include <cstdio>

#include "core/machine/machine.hpp"

static int failures = 0;

static void check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAILED: %s\n", what);
        ++failures;
    }
}

static bool near(float a, float b) { return std::fabs(a - b) < 1e-3f; }

static float pendulum(int counts) {
    return machine::pendulum_angle(static_cast<std::uint16_t>(counts), machine::kPendulumZero);
}

int main() {
    const float pi = 3.14159265f;

    // One turn of the motor is 8192 counts, and moves the cart 6 cm.
    check(near(machine::cart_position(500, 500), 0.0f), "cart at zero");
    check(near(machine::cart_position(8192, 0), -0.060f), "towards the motor is negative");
    check(near(machine::cart_position(-8192, 0), 0.060f), "towards the roller is positive");

    // From the swing test: about 13729 when held to the right, and 5345 to the left.
    check(near(pendulum(1147), 0.0f), "hanging still is 0");
    check(pendulum(13729) > 1.3f && pendulum(13729) < 1.6f,
          "held to the right is about +90 degrees");
    check(pendulum(5345) < -1.5f && pendulum(5345) > -1.7f,
          "held to the left is about -90 degrees");
    check(near(std::fabs(pendulum(1147 + 8192)), pi), "upright is 180 degrees");

    if (failures == 0) std::printf("all tests passed\n");
    return failures == 0 ? 0 : 1;
}
