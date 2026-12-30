#include "core/pendulum_encoder/amt21.hpp"

namespace amt21 {
namespace {

bool HasOddNumberOfOnes(std::uint16_t bits) {
    bool odd = false;
    for (; bits != 0; bits >>= 1) {
        odd ^= (bits & 1) != 0;
    }
    return odd;
}

}  // namespace

Status Decode(std::uint8_t low, std::uint8_t high, std::uint16_t& count) {
    const auto word = static_cast<std::uint16_t>(high << 8 | low);

    // The top two bits are check bits. One covers the odd-numbered bits and the
    // other the even-numbered bits. Each group must have an odd number of ones.
    if (!HasOddNumberOfOnes(word & 0xAAAA) || !HasOddNumberOfOnes(word & 0x5555)) {
        return Status::kChecksumFailed;
    }

    count = static_cast<std::uint16_t>(word & 0x3FFF);  // remove the check bits 
    return Status::kOk;
}

float CountsToAngle(std::uint16_t counts, std::uint16_t zero, int sign) {
    constexpr int kHalfTurn = kCountsPerTurn / 2;
    constexpr float kRadiansPerCount = 2.0f * 3.14159265f / kCountsPerTurn;

    // Wrap while still in whole counts, so the wrap is exact.
    int diff = sign * (static_cast<int>(counts) - static_cast<int>(zero));
    if (diff >= kHalfTurn) diff -= kCountsPerTurn;
    if (diff < -kHalfTurn) diff += kCountsPerTurn;
    return static_cast<float>(diff) * kRadiansPerCount;
}

}  // namespace amt21
