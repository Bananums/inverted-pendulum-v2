// Tests the shared ODrive code. No hardware needed.
#include <cstdio>

#include "core/odrive/odrive_can.hpp"

static int failures = 0;

static void check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAILED: %s\n", what);
        ++failures;
    }
}

int main() {
    check(odrive::CanId(0, 0x0A) == 0x00A, "ID for node 0");
    check(odrive::CanId(3, 0x09) == 0x069, "ID for node 3");

    // Recorded from the real motor after about one turn by hand.
    const CanFrame recorded{0x00A, 8, {0xbe, 0xdd, 0xff, 0xff, 0xbe, 0x1d, 0x00, 0x00}};
    std::int32_t count = 0;
    check(odrive::DecodeEncoderCount(recorded, 0, count) == odrive::Status::kOk, "count is accepted");
    check(count == -8770, "negative count");

    const CanFrame one_turn{0x00A, 8, {0x00, 0x20, 0x00, 0x00, 0, 0, 0, 0}};
    check(odrive::DecodeEncoderCount(one_turn, 0, count) == odrive::Status::kOk,
          "one turn is accepted");
    check(count == 8192, "positive count");
    check(odrive::CountsToTurns(8192) == 1.0f, "one turn");
    check(odrive::CountsToTurns(-4096) == -0.5f, "half a turn back");

    count = 123;
    check(odrive::DecodeEncoderCount(recorded, 1, count) == odrive::Status::kOtherMessage,
          "other node is ignored");
    CanFrame other = recorded;
    other.id = 0x009;
    check(odrive::DecodeEncoderCount(other, 0, count) == odrive::Status::kOtherMessage,
          "other message is ignored");
    CanFrame too_short = recorded;
    too_short.size = 4;
    check(odrive::DecodeEncoderCount(too_short, 0, count) == odrive::Status::kOtherMessage,
          "short message is rejected");
    check(count == 123, "an ignored message does not change the count");

    // Recorded from the real ODrive with the motor off and no errors.
    const CanFrame idle{0x001, 8, {0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x80}};
    odrive::Heartbeat heartbeat;
    check(odrive::DecodeHeartbeat(idle, 0, heartbeat) == odrive::Status::kOk, "heartbeat is accepted");
    check(heartbeat.axis_error == 0 && heartbeat.axis_state == 1, "heartbeat");
    check(!heartbeat.part_error, "no error in the parts");
    CanFrame overspeed = idle;
    overspeed.data[7] = 0x81;
    check(odrive::DecodeHeartbeat(overspeed, 0, heartbeat) == odrive::Status::kOk &&
              heartbeat.part_error,
          "error in the controller part");
    CanFrame pressed = idle;
    pressed.data[1] = 0x20;
    check(odrive::DecodeHeartbeat(pressed, 0, heartbeat) == odrive::Status::kOk &&
              heartbeat.axis_error == 0x2000,
          "end switch error");
    check(odrive::DecodeHeartbeat(recorded, 0, heartbeat) == odrive::Status::kOtherMessage,
          "position is not a heartbeat");
    check(heartbeat.axis_error == 0x2000, "an ignored message does not change the heartbeat");

    check(odrive::EncodeClearErrors(0).id == 0x018, "clear errors");
    const CanFrame torque = odrive::EncodeTorque(0, 0.5f);  // 0.5 is 0x3F000000 as a float
    check(torque.id == 0x00E && torque.size == 4 && torque.data[3] == 0x3F && torque.data[0] == 0,
          "torque, lowest byte first");

    if (failures == 0) std::printf("all tests passed\n");
    return failures == 0 ? 0 : 1;
}
