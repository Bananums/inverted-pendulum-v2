#include "core/odrive/odrive_can.hpp"

namespace odrive {
namespace {

// Puts four bytes together to one number. The lowest byte comes first.
std::int32_t read_int32(const CanFrame& frame, int start) {
    std::uint32_t value = 0;
    for (int i = 0; i < 4; ++i) {
        value |= static_cast<std::uint32_t>(frame.data[start + i]) << (8 * i);
    }
    return static_cast<std::int32_t>(value);
}

}  // namespace

std::optional<std::int32_t> decode_encoder_count(const CanFrame& frame, std::uint32_t node) {
    if (frame.id != can_id(node, kEncoderCount) || frame.size != 8) return std::nullopt;
    return read_int32(frame, 0);  // bytes 4 to 7 are the position within one turn
}

float counts_to_turns(std::int32_t counts) {
    return static_cast<float>(counts) / kCountsPerTurn;
}

}  // namespace odrive
