// AMT21 pendulum encoder: what the bytes mean.
// Shared by the PC and the ESP32, so no serial port, clock or OS code in here.
#pragma once

#include <cstdint>
#include <optional>

namespace amt21 {

// Sending this one byte (the encoder's address) asks for its position.
constexpr std::uint8_t kPositionRequest = 0x54;
constexpr int kReplySize = 2;
constexpr int kCountsPerTurn = 16384;  // 14 bits

// Turns the two reply bytes, in the order received, into a position of 0..16383.
// Returns nothing if the check bits are wrong.
std::optional<std::uint16_t> decode(std::uint8_t low, std::uint8_t high);

// Angle in radians, in [-pi, pi), measured from the count `zero`.
// `sign` is +1 or -1 and sets which way is positive.
float counts_to_angle(std::uint16_t counts, std::uint16_t zero, int sign);

}  // namespace amt21
