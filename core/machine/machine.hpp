// The numbers that belong to this machine, and what the sensor counts mean on it.
// Shared by the PC and the ESP32.
//
// Seen from the front, with the motor to the left: the cart is positive to the right, and
// the pendulum is positive counter-clockwise. Hanging still is 0.
#ifndef CORE_MACHINE_MACHINE_HPP_
#define CORE_MACHINE_MACHINE_HPP_

#include <cstdint>

namespace machine {

constexpr float kMetresPerTurn = 0.060f;  // 30 teeth, 2 mm between them
constexpr int kCartSign = -1;             // the ODrive counts up towards the motor
constexpr std::uint16_t kPendulumZero = 1147;  // the expected count when hanging still
constexpr int kPendulumSign = -1;         // the encoder counts up clockwise

// Cart position in metres, measured from the count `zero`.
float cart_position(std::int32_t counts, std::int32_t zero);

// Pendulum angle in radians, in [-pi, pi), measured from the count `zero`.
float pendulum_angle(std::uint16_t counts, std::uint16_t zero);

}  // namespace machine

#endif  // CORE_MACHINE_MACHINE_HPP_
