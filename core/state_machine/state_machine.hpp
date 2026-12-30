// Decides which phase the machine is in. Shared by the PC and the ESP32.
//
// It only sees readings and the time, and does not know about CAN, serial ports or clocks. It can
// therefore be tested without the machine. The motor is not turned on yet.
#ifndef CORE_STATE_MACHINE_STATE_MACHINE_HPP_
#define CORE_STATE_MACHINE_STATE_MACHINE_HPP_

#include <cstdint>
#include <optional>

#include "core/odrive/odrive_can.hpp"

enum class State {
    kCheckWatchdog,  // proves that the ODrive turns the motor off when nobody talks to it
    kWaitForRest,  // waits until the pendulum hangs still, and stores its zero
    kReady,        // set up, and waiting
    kFault,        // something is wrong. Only a restart of the program leaves this state
};

enum class Fault {
    kNone,
    kPendulumLost,       // no valid pendulum reading for too long
    kCartLost,           // no motor position for too long
    kOdriveLost,         // no heartbeat for too long
    kOdriveError,        // the ODrive reports an error
    kWatchdogOff,        // the ODrive does not react when nobody talks to it
    kPendulumWrongRest,  // hangs still, but not where it should
};

// What arrived since the last round. Empty if there was nothing new.
struct Readings {
    std::optional<std::uint16_t> pendulum_count;
    std::optional<std::int32_t> motor_count;
    std::optional<odrive::Heartbeat> heartbeat;
};

// What to send to the ODrive this round.
struct Command {
    bool talk = false;          // false: send nothing, so that the watchdog runs out
    bool clear_errors = false;  // sent before the torque
    float torque_nm = 0;
};

class StateMachine {
public:
    // `time_s` is the time in seconds from any fixed point, and is only used for differences.
    explicit StateMachine(double time_s);

    // Call once every round.
    Command update(double time_s, const Readings& readings);

    State state() const { return state_; }
    Fault fault() const { return fault_; }
    std::uint16_t pendulum_zero() const { return pendulum_zero_; }  // valid after kWaitForRest

private:
    Command stop(Fault fault);
    Command check_watchdog(double time_s, const Readings& readings);
    void wait_for_rest(double time_s, const Readings& readings);

    State state_ = State::kCheckWatchdog;
    Fault fault_ = Fault::kNone;

    // When each reading last arrived
    double pendulum_time_, motor_time_, heartbeat_time_;

    // The steps of the watchdog check
    enum class Check { kStart, kClearing, kSilent, kClearingAgain };
    Check check_ = Check::kStart;
    double check_since_;

    // The still period so far, in counts from the expected zero
    bool still_ = false;
    double still_since_ = 0;
    int lowest_ = 0, highest_ = 0;
    std::uint16_t pendulum_zero_ = 0;
};

const char* name(State state);
const char* explain(Fault fault);

#endif  // CORE_STATE_MACHINE_STATE_MACHINE_HPP_
