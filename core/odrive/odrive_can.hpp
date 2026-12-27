// ODrive over CAN: what the messages mean, for firmware 0.5.6.
// Shared by the PC and the ESP32.
#pragma once

#include <cstdint>
#include <optional>

#include "core/can/can_frame.hpp"

namespace odrive {

constexpr int kCountsPerTurn = 8192;  // AMT102-V motor encoder

// Message types, the lowest 5 bits of the CAN ID
constexpr std::uint32_t kHeartbeat = 0x01;        // state and errors
constexpr std::uint32_t kEncoderEstimates = 0x09;  // position and speed, 0 until the motor has run
constexpr std::uint32_t kEncoderCount = 0x0A;      // position in counts, always works
constexpr std::uint32_t kMotorCurrent = 0x14;      // requested and measured
constexpr std::uint32_t kBusVoltageCurrent = 0x17; // supply voltage and current

// The CAN ID is the node ID followed by the message type.
constexpr std::uint32_t can_id(std::uint32_t node, std::uint32_t type) {
    return (node << 5) | type;
}

// Returns the motor position in counts, which is 0 when the ODrive starts.
// Returns nothing if this is another message, or from another node.
std::optional<std::int32_t> decode_encoder_count(const CanFrame& frame, std::uint32_t node);

float counts_to_turns(std::int32_t counts);

}  // namespace odrive
