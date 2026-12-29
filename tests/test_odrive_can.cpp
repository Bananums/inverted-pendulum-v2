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
    check(odrive::can_id(0, 0x0A) == 0x00A, "ID for node 0");
    check(odrive::can_id(3, 0x09) == 0x069, "ID for node 3");

    // Recorded from the real motor after about one turn by hand.
    const CanFrame recorded{0x00A, 8, {0xbe, 0xdd, 0xff, 0xff, 0xbe, 0x1d, 0x00, 0x00}};
    check(odrive::decode_encoder_count(recorded, 0) == -8770, "negative count");

    const CanFrame one_turn{0x00A, 8, {0x00, 0x20, 0x00, 0x00, 0, 0, 0, 0}};
    check(odrive::decode_encoder_count(one_turn, 0) == 8192, "positive count");
    check(odrive::counts_to_turns(8192) == 1.0f, "one turn");
    check(odrive::counts_to_turns(-4096) == -0.5f, "half a turn back");

    check(!odrive::decode_encoder_count(recorded, 1), "other node is ignored");
    CanFrame other = recorded;
    other.id = 0x009;
    check(!odrive::decode_encoder_count(other, 0), "other message is ignored");
    CanFrame too_short = recorded;
    too_short.size = 4;
    check(!odrive::decode_encoder_count(too_short, 0), "short message is rejected");

    // Recorded from the real ODrive with the motor off and no errors.
    const CanFrame idle{0x001, 8, {0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x80}};
    const auto heartbeat = odrive::decode_heartbeat(idle, 0);
    check(heartbeat && heartbeat->axis_error == 0 && heartbeat->axis_state == 1, "heartbeat");
    check(!heartbeat->part_error, "no error in the parts");
    CanFrame overspeed = idle;
    overspeed.data[7] = 0x81;
    check(odrive::decode_heartbeat(overspeed, 0)->part_error, "error in the controller part");
    CanFrame pressed = idle;
    pressed.data[1] = 0x20;
    check(odrive::decode_heartbeat(pressed, 0)->axis_error == 0x2000, "end switch error");
    check(!odrive::decode_heartbeat(recorded, 0), "position is not a heartbeat");

    check(odrive::encode_clear_errors(0).id == 0x018, "clear errors");
    const CanFrame torque = odrive::encode_torque(0, 0.5f);  // 0.5 is 0x3F000000 as a float
    check(torque.id == 0x00E && torque.size == 4 && torque.data[3] == 0x3F && torque.data[0] == 0,
          "torque, lowest byte first");

    if (failures == 0) std::printf("all tests passed\n");
    return failures == 0 ? 0 : 1;
}
