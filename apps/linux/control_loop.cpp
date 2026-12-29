// The control program for the PC. 200 times per second it reads the sensors and updates the state
// machine. The motor is not turned on yet. Stop with Ctrl+C.
//
// The cart position is 0 where the cart stands when the program starts.
//
// Usage: control_loop

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <optional>
#include <thread>

#include "apps/linux/encoder_port.hpp"
#include "core/can/can_frame.hpp"
#include "core/machine/machine.hpp"
#include "core/odrive/odrive_can.hpp"
#include "core/pendulum_encoder/amt21.hpp"
#include "core/state_machine/state_machine.hpp"
#include "platform/linux/can_socket.hpp"
#include "platform/linux/serial_port.hpp"

using Clock = std::chrono::steady_clock;

constexpr std::chrono::milliseconds kPeriod(5);  // 200 Hz
constexpr int kReadDeadlineMs = 3;
constexpr int kPrintEvery = 20;           // cycles, ten times per second
constexpr std::uint32_t kMotorNode = 0;   // M0 on the ODrive

// Asks the pendulum encoder for its count. Returns nothing if there is no valid reply in time.
static std::optional<std::uint16_t> read_pendulum(SerialPort& port) {
    std::uint8_t reply[amt21::kReplySize];
    port.discard_input();  // drops a late reply to an earlier request
    port.write_byte(amt21::kPositionRequest);
    if (!port.read_exact(reply, sizeof reply, kReadDeadlineMs)) return std::nullopt;
    return amt21::decode(reply[0], reply[1]);
}

// Puts everything that has arrived over CAN since the last round into the readings. The ODrive
// sends its position every 2 ms and its state every 20 ms, without being asked.
static void read_odrive(CanSocket& can, Readings& readings) {
    CanFrame frame;
    while (can.read(frame, 0)) {
        if (const auto count = odrive::decode_encoder_count(frame, kMotorNode)) {
            readings.motor_count = count;
        } else if (const auto heartbeat = odrive::decode_heartbeat(frame, kMotorNode)) {
            // Keep an error if a later message in the same round has none.
            if (!readings.heartbeat ||
                (readings.heartbeat->axis_error == 0 && !readings.heartbeat->part_error)) {
                readings.heartbeat = heartbeat;
            }
        }
    }
}

int main() {
    try {
        SerialPort port(kEncoderPort);
        if (!port.set_low_latency()) std::printf("warning: no low latency mode\n");
        CanSocket can("can0");

        const auto start = Clock::now();
        const auto seconds = [&] { return std::chrono::duration<double>(Clock::now() - start).count(); };

        StateMachine machine_state(seconds());
        State shown = machine_state.state();
        std::printf("%s\n", name(shown));

        std::optional<std::int32_t> cart_zero;
        long late = 0;
        auto cycle_start = start + kPeriod;
        for (long cycle = 0;; ++cycle) {
            std::this_thread::sleep_until(cycle_start);

            Readings readings;
            readings.pendulum_count = read_pendulum(port);
            read_odrive(can, readings);
            if (!cart_zero) cart_zero = readings.motor_count;

            const Command command = machine_state.update(seconds(), readings);
            if (command.clear_errors) can.write(odrive::encode_clear_errors(kMotorNode));
            if (command.talk) can.write(odrive::encode_torque(kMotorNode, command.torque_nm));

            if (machine_state.state() == State::kFault) {
                std::printf("FAULT: %s\n", explain(machine_state.fault()));
                return 1;
            }
            if (machine_state.state() != shown) {
                shown = machine_state.state();
                std::printf("%s\n", name(shown));
                if (shown == State::kReady) {
                    std::printf("  pendulum zero at count %d\n", machine_state.pendulum_zero());
                }
            }
            if (cycle % kPrintEvery == 0 && readings.motor_count && readings.pendulum_count) {
                const std::uint16_t zero = shown == State::kReady ? machine_state.pendulum_zero()
                                                                 : machine::kPendulumZero;
                std::printf("  cart %+7.2f cm   pendulum %+7.2f deg   late %ld\n",
                            100 * machine::cart_position(*readings.motor_count, *cart_zero),
                            machine::pendulum_angle(*readings.pendulum_count, zero) * 180.0f / 3.14159265f,
                            late);
            }
            std::fflush(stdout);

            // Keep to the fixed schedule. Skip cycles that have already passed.
            cycle_start += kPeriod;
            const auto now = Clock::now();
            if (now >= cycle_start) {
                ++late;
                while (cycle_start <= now) cycle_start += kPeriod;
            }
        }
    } catch (const std::exception& error) {
        std::fprintf(stderr, "error: %s\n", error.what());
        return 1;
    }
}
