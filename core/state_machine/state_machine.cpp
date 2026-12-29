#include "core/state_machine/state_machine.hpp"

#include <algorithm>
#include <cstdlib>

#include "core/machine/machine.hpp"
#include "core/pendulum_encoder/amt21.hpp"

namespace {

constexpr double kReadingTimeout = 0.025;   // seconds, 5 rounds
constexpr double kHeartbeatTimeout = 0.1;   // seconds, it is sent every 20 ms
constexpr double kClearTimeout = 0.2;       // seconds until a cleared error must be gone
constexpr double kWatchdogTimeout = 0.5;    // seconds until the watchdog must react, it is set to 0.1
constexpr double kStillTime = 2.0;          // seconds, longer than one swing of 1.53 s
constexpr int kStillCounts = 4;             // counts between lowest and highest, 0.09 degrees
constexpr int kLargestZeroError = 23;       // counts from the expected zero, 0.5 degrees

// Counts from the expected zero, the short way around.
int from_expected_zero(std::uint16_t count) {
    int difference = static_cast<int>(count) - machine::kPendulumZero;
    if (difference >= amt21::kCountsPerTurn / 2) difference -= amt21::kCountsPerTurn;
    if (difference < -amt21::kCountsPerTurn / 2) difference += amt21::kCountsPerTurn;
    return difference;
}

}  // namespace

StateMachine::StateMachine(double time_s)
    : pendulum_time_(time_s), motor_time_(time_s), heartbeat_time_(time_s), check_since_(time_s) {}

Command StateMachine::stop(Fault fault) {
    state_ = State::kFault;
    fault_ = fault;
    return {};  // silence: the watchdog turns the motor off if nothing else has
}

Command StateMachine::update(double time_s, const Readings& readings) {
    if (state_ == State::kFault) return {};

    // These must hold in every state.
    if (readings.pendulum_count) pendulum_time_ = time_s;
    if (readings.motor_count) motor_time_ = time_s;
    if (readings.heartbeat) heartbeat_time_ = time_s;
    if (readings.heartbeat) {
        // The watchdog error is only expected while the watchdog is being checked.
        const std::uint32_t expected = state_ == State::kCheckWatchdog ? odrive::kWatchdogError : 0;
        if (readings.heartbeat->part_error || (readings.heartbeat->axis_error & ~expected)) {
            return stop(Fault::kOdriveError);
        }
    }
    if (time_s - motor_time_ > kReadingTimeout) return stop(Fault::kCartLost);
    if (time_s - pendulum_time_ > kReadingTimeout) return stop(Fault::kPendulumLost);
    if (time_s - heartbeat_time_ > kHeartbeatTimeout) return stop(Fault::kOdriveLost);

    switch (state_) {
        case State::kCheckWatchdog: return check_watchdog(time_s, readings);
        case State::kWaitForRest: wait_for_rest(time_s, readings); break;
        case State::kReady: break;
        case State::kFault: break;
    }
    if (state_ == State::kFault) return {};
    Command command;
    command.talk = true;
    return command;
}

// An old watchdog error does not prove that the watchdog works now. The error is therefore cleared,
// and must come back when nothing is sent.
Command StateMachine::check_watchdog(double time_s, const Readings& readings) {
    const auto next = [&](Check check) {
        check_ = check;
        check_since_ = time_s;
    };
    Command clear;
    clear.talk = clear.clear_errors = true;
    Command talk;
    talk.talk = true;

    const double waited = time_s - check_since_;
    const bool heard = readings.heartbeat.has_value();
    const bool error = heard && readings.heartbeat->axis_error != 0;

    switch (check_) {
        case Check::kStart:  // wait for a heartbeat, so that other errors are seen and not cleared
            if (!heard) return {};
            next(Check::kClearing);
            return clear;
        case Check::kClearing:  // sends nothing more, so the watchdog is already running out
            if (heard && !error) next(Check::kSilent);
            else if (waited > kClearTimeout) return stop(Fault::kOdriveError);
            return {};
        case Check::kSilent:
            if (error) {
                next(Check::kClearingAgain);
                return clear;
            }
            if (waited > kWatchdogTimeout) return stop(Fault::kWatchdogOff);
            return {};
        case Check::kClearingAgain:  // from now on there is a message every round
            if (heard && !error) state_ = State::kWaitForRest;
            else if (waited > kClearTimeout) return stop(Fault::kOdriveError);
            return talk;
    }
    return {};
}

void StateMachine::wait_for_rest(double time_s, const Readings& readings) {
    if (!readings.pendulum_count) return;
    const int count = from_expected_zero(*readings.pendulum_count);

    if (still_) {
        lowest_ = std::min(lowest_, count);
        highest_ = std::max(highest_, count);
    }
    if (!still_ || highest_ - lowest_ > kStillCounts) {  // it moved, so start again
        still_ = true;
        still_since_ = time_s;
        lowest_ = highest_ = count;
        return;
    }
    if (time_s - still_since_ < kStillTime) return;

    const int zero = (lowest_ + highest_) / 2;
    if (std::abs(zero) > kLargestZeroError) {
        stop(Fault::kPendulumWrongRest);
        return;
    }
    pendulum_zero_ = static_cast<std::uint16_t>(
        (machine::kPendulumZero + zero + amt21::kCountsPerTurn) % amt21::kCountsPerTurn);
    state_ = State::kReady;
}

const char* name(State state) {
    switch (state) {
        case State::kCheckWatchdog: return "CHECK WATCHDOG";
        case State::kWaitForRest: return "WAIT FOR REST";
        case State::kReady: return "READY";
        case State::kFault: return "FAULT";
    }
    return "?";
}

const char* explain(Fault fault) {
    switch (fault) {
        case Fault::kNone: return "no fault";
        case Fault::kPendulumLost: return "no readings from the pendulum encoder";
        case Fault::kCartLost: return "no motor position from the ODrive";
        case Fault::kOdriveLost: return "no heartbeat from the ODrive";
        case Fault::kOdriveError: return "the ODrive reports an error";
        case Fault::kWatchdogOff:
            return "the ODrive's watchdog does not react. Run tools/odrive/configure.py --watchdog";
        case Fault::kPendulumWrongRest:
            return "the pendulum hangs still in the wrong place. Is it leaning on something?";
    }
    return "?";
}
