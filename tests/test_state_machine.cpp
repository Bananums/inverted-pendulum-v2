// Tests the state machine with made-up readings. No hardware needed.
#include <cmath>
#include <cstdint>
#include <cstdio>

#include "core/state_machine/state_machine.hpp"

static int failures = 0;

static void check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAILED: %s\n", what);
        ++failures;
    }
}

// A machine where all is well and the pendulum hangs still. Each test changes something.
// The ODrive has a watchdog of 0.1 s, and sends a heartbeat every 20 ms.
struct Machine {
    bool watchdog_on = true;
    bool heartbeats = true;
    bool part_error = false;
    std::uint32_t error = odrive::kWatchdogError;  // nobody has talked to it before the start
    double fed = -1;
    int round = 0;
    double time = 0;
    StateMachine states{0};
    Readings readings;

    Machine() {
        readings.pendulum_count = 1147;
        readings.motor_count = 0;
    }
    void run(double seconds) {
        for (int i = 0; i < std::lround(seconds * 200); ++i) {
            time += 0.005;
            if (watchdog_on && time - fed > 0.1) error |= odrive::kWatchdogError;
            readings.heartbeat.reset();
            if (heartbeats && ++round % 4 == 0) {
                readings.heartbeat = odrive::Heartbeat{error, 1, part_error};
            }
            const Command command = states.update(time, readings);
            if (command.talk || command.clear_errors) fed = time;
            if (command.clear_errors) error = 0;
        }
    }
    void swing(double seconds, double counts) {
        for (int i = 0; i < std::lround(seconds * 200); ++i) {
            const double angle = counts * std::sin(2 * 3.14159265 * time / 1.53);
            readings.pendulum_count = static_cast<std::uint16_t>(std::lround(1147 + angle));
            run(0.005);
        }
    }
    void pass_watchdog_check() {
        while (states.state() == State::kCheckWatchdog && time < 2) run(0.005);
    }
    bool stopped_by(Fault fault) const {
        return states.state() == State::kFault && states.fault() == fault;
    }
};

int main() {
    {
        Machine m;
        m.pass_watchdog_check();
        check(m.states.state() == State::kWaitForRest, "watchdog check passes");
        check(m.time > 0.1 && m.time < 0.4, "it waits for the watchdog, but not for long");
        m.run(10);
        check(m.states.state() == State::kReady && m.error == 0, "the watchdog is fed afterwards");
    }
    {
        Machine m;
        m.error = 0;  // the program was started again at once
        m.pass_watchdog_check();
        check(m.states.state() == State::kWaitForRest, "no error at the start is fine");
    }
    {
        Machine m;
        m.watchdog_on = false;  // but there is an old error from when it was on
        m.run(1);
        check(m.stopped_by(Fault::kWatchdogOff), "an old error is not proof");
    }
    {
        Machine m;
        m.error = odrive::kWatchdogError | 0x2000;
        m.run(0.1);
        check(m.stopped_by(Fault::kOdriveError), "another error at the start");
        check(m.error & 0x2000, "and it is not cleared");
    }
    {
        Machine m;
        m.part_error = true;
        m.run(0.1);
        check(m.stopped_by(Fault::kOdriveError), "an error in a part of the ODrive");
    }
    {
        Machine m;
        m.pass_watchdog_check();
        m.run(1.9);
        check(m.states.state() == State::kWaitForRest, "waits for two seconds");
        m.run(0.2);
        check(m.states.state() == State::kReady, "ready when it has been still");
        check(m.states.pendulum_zero() == 1147, "the zero is stored");
    }
    {
        Machine m;
        m.pass_watchdog_check();
        m.swing(10, 20);  // less than half a degree each way
        check(m.states.state() == State::kWaitForRest, "a small swing is not still");
        m.readings.pendulum_count = 1150;
        m.run(2.1);
        check(m.states.state() == State::kReady, "ready when the swing has stopped");
        check(m.states.pendulum_zero() == 1150, "the zero is measured, not assumed");
    }
    {
        Machine m;
        m.readings.pendulum_count = 1147 + 60;
        m.run(3);
        check(m.stopped_by(Fault::kPendulumWrongRest), "leaning pendulum");
    }
    {
        Machine m;
        m.readings.pendulum_count = 1147 + 8192;
        m.run(3);
        check(m.stopped_by(Fault::kPendulumWrongRest), "held upright");
    }
    {
        Machine m;
        m.run(3);
        m.readings.pendulum_count.reset();
        m.run(0.02);
        check(m.states.state() == State::kReady, "a few missing readings are accepted");
        m.run(0.02);
        check(m.stopped_by(Fault::kPendulumLost), "pendulum lost");
        m.readings.pendulum_count = 1147;
        m.run(5);
        check(m.stopped_by(Fault::kPendulumLost), "a fault does not go away by itself");
    }
    {
        Machine m;
        m.run(1);
        m.readings.motor_count.reset();
        m.run(0.04);
        check(m.stopped_by(Fault::kCartLost), "cart lost");
    }
    {
        Machine m;
        m.run(1);
        m.heartbeats = false;
        m.run(0.14);
        check(m.stopped_by(Fault::kOdriveLost), "heartbeat lost");
    }
    {
        Machine m;
        m.run(3);
        m.error = 0x2000;
        m.run(0.02);
        check(m.stopped_by(Fault::kOdriveError), "error from the ODrive");
    }

    if (failures == 0) std::printf("all tests passed\n");
    return failures == 0 ? 0 : 1;
}
