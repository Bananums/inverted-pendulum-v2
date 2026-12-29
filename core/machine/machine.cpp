#include "core/machine/machine.hpp"

#include "core/odrive/odrive_can.hpp"
#include "core/pendulum_encoder/amt21.hpp"

namespace machine {

float cart_position(std::int32_t counts, std::int32_t zero) {
    return kCartSign * odrive::counts_to_turns(counts - zero) * kMetresPerTurn;
}

float pendulum_angle(std::uint16_t counts, std::uint16_t zero) {
    return amt21::counts_to_angle(counts, zero, kPendulumSign);
}

}  // namespace machine
