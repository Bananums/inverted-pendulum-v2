// AMT21 pendulum encoder: what the bytes mean.
// Shared by the PC and the ESP32, so no serial port, clock or OS code in here.
#ifndef CORE_PENDULUM_ENCODER_AMT21_HPP_
#define CORE_PENDULUM_ENCODER_AMT21_HPP_

#include <cstdint>

namespace amt21 {

// Sending this one byte (the encoder's address) asks for its position.
constexpr std::uint8_t kPositionRequest = 0x54;
constexpr int kReplySize = 2;
constexpr int kCountsPerTurn = 16384;  // 14 bits

enum class [[nodiscard]] Status {
    kOk,
    kChecksumFailed
};

// Turns the two reply bytes, in the order received, into a position of 0..16383.
// Returns nothing if the check bits are wrong.
 Status Decode(std::uint8_t low, std::uint8_t high, std::uint16_t& count);

// Angle in radians, in [-pi, pi), measured from the count `zero`.
// `sign` is +1 or -1 and sets which way is positive.
float CountsToAngle(std::uint16_t counts, std::uint16_t zero, int sign);

}  // namespace amt21

#endif  // CORE_PENDULUM_ENCODER_AMT21_HPP_
