#include "core/odrive/odrive_can.hpp"

#include <cstring>

namespace odrive {
namespace {

// Puts four bytes together to one number. The lowest byte comes first.
std::int32_t ReadInt32(const CanFrame& frame, int start) {
    std::uint32_t value = 0;
    for (int i = 0; i < 4; ++i) {
        value |= static_cast<std::uint32_t>(frame.data[start + i]) << (8 * i);
    }
    return static_cast<std::int32_t>(value);
}

}  // namespace

Status DecodeEncoderCount(const CanFrame& frame, std::uint32_t node, std::int32_t& count) {
    if (frame.id != CanId(node, kEncoderCount) || frame.size != 8) return Status::kOtherMessage;
    count = ReadInt32(frame, 0);  // bytes 4 to 7 are the position within one turn
    return Status::kOk;
}

Status DecodeHeartbeat(const CanFrame& frame, std::uint32_t node, Heartbeat& heartbeat) {
    if (frame.id != CanId(node, kHeartbeat) || frame.size != 8) return Status::kOtherMessage;
    heartbeat.axis_error = static_cast<std::uint32_t>(ReadInt32(frame, 0));
    heartbeat.axis_state = frame.data[4];
    heartbeat.part_error = (frame.data[5] | frame.data[6] | frame.data[7]) & 1;
    return Status::kOk;
}

CanFrame EncodeClearErrors(std::uint32_t node) {
    CanFrame frame;
    frame.id = CanId(node, kClearErrors);
    return frame;
}

CanFrame EncodeTorque(std::uint32_t node, float torque_nm) {
    std::uint32_t bits;
    static_assert(sizeof bits == sizeof torque_nm);
    std::memcpy(&bits, &torque_nm, sizeof bits);
    CanFrame frame;
    frame.id = CanId(node, kInputTorque);
    frame.size = 4;
    for (int i = 0; i < 4; ++i) frame.data[i] = static_cast<std::uint8_t>(bits >> (8 * i));
    return frame;
}

float CountsToTurns(std::int32_t counts) {
    return static_cast<float>(counts) / kCountsPerTurn;
}

}  // namespace odrive
