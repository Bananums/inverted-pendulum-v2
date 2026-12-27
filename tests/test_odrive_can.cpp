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

    if (failures == 0) std::printf("all tests passed\n");
    return failures == 0 ? 0 : 1;
}
