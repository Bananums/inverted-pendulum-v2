#include "core/odrive/odrive_can.hpp"

#include <cstring>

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

std::optional<Heartbeat> decode_heartbeat(const CanFrame& frame, std::uint32_t node) {
    if (frame.id != can_id(node, kHeartbeat) || frame.size != 8) return std::nullopt;
    const bool part_error = (frame.data[5] | frame.data[6] | frame.data[7]) & 1;
    return Heartbeat{static_cast<std::uint32_t>(read_int32(frame, 0)), frame.data[4], part_error};
}

CanFrame encode_clear_errors(std::uint32_t node) {
    CanFrame frame;
    frame.id = can_id(node, kClearErrors);
    return frame;
}

CanFrame encode_torque(std::uint32_t node, float torque_nm) {
    std::uint32_t bits;
    static_assert(sizeof bits == sizeof torque_nm);
    std::memcpy(&bits, &torque_nm, sizeof bits);
    CanFrame frame;
    frame.id = can_id(node, kInputTorque);
    frame.size = 4;
    for (int i = 0; i < 4; ++i) frame.data[i] = static_cast<std::uint8_t>(bits >> (8 * i));
    return frame;
}

float counts_to_turns(std::int32_t counts) {
    return static_cast<float>(counts) / kCountsPerTurn;
}

}  // namespace odrive
