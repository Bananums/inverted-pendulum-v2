// ODrive over CAN: what the messages mean, for firmware 0.5.6.
// Shared by the PC and the ESP32.
#ifndef CORE_ODRIVE_ODRIVE_CAN_HPP_
#define CORE_ODRIVE_ODRIVE_CAN_HPP_

#include <cstdint>

#include "core/can/can_frame.hpp"

namespace odrive {

constexpr int kCountsPerTurn = 8192;  // AMT102-V motor encoder

// Message types, the lowest 5 bits of the CAN ID
constexpr std::uint32_t kHeartbeat = 0x01;        // state and errors
constexpr std::uint32_t kEncoderEstimates = 0x09;  // position and speed, 0 until the motor has run
constexpr std::uint32_t kEncoderCount = 0x0A;      // position in counts, always works
constexpr std::uint32_t kInputTorque = 0x0E;       // to the ODrive: the torque to give
constexpr std::uint32_t kMotorCurrent = 0x14;      // requested and measured
constexpr std::uint32_t kBusVoltageCurrent = 0x17; // supply voltage and current
constexpr std::uint32_t kClearErrors = 0x18;       // to the ODrive

// Error bits in the heartbeat
constexpr std::uint32_t kWatchdogError = 0x800;    // no message for too long

enum class [[nodiscard]] Status {
    kOk,
    kOtherMessage,  // not this type of message, or from another node. Happens all the time
};

// The CAN ID is the node ID followed by the message type.
constexpr std::uint32_t CanId(std::uint32_t node, std::uint32_t type) {
    return (node << 5) | type;
}

// Gives the motor position in counts, which is 0 when the ODrive starts.
// `count` is only changed when the result is kOk.
Status DecodeEncoderCount(const CanFrame& frame, std::uint32_t node, std::int32_t& count);

// The ODrive's own state and errors. An error of 0 means that all is well.
struct Heartbeat {
    std::uint32_t axis_error = 0;
    std::uint8_t axis_state = 0;  // 1 is idle: the motor is off
    bool part_error = false;      // error in the motor, the encoder or the controller part
};

// `heartbeat` is only changed when the result is kOk.
Status DecodeHeartbeat(const CanFrame& frame, std::uint32_t node, Heartbeat& heartbeat);

// Messages to the ODrive. Any message to a node also feeds its watchdog.
CanFrame EncodeClearErrors(std::uint32_t node);
CanFrame EncodeTorque(std::uint32_t node, float torque_nm);  // only used when the motor is on

float CountsToTurns(std::int32_t counts);

}  // namespace odrive

#endif  // CORE_ODRIVE_ODRIVE_CAN_HPP_
