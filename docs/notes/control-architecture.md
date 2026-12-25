# Control architecture and 300 Hz target

Status: design proposal; communication timing and closed-loop performance are untested.

## Hardware and responsibilities

Confirmed by the builder:

- Linux PC: target outer control/model update rate of 300 Hz.
- AMT213F-V on the pendulum, using the 8 mm sleeve, connected through a Waveshare USB–RS-485 converter.
- ODrive v3.6 drives the cart motor; its AMT102 encoder connects directly to the ODrive.
- CANable connects the PC to the ODrive for feedback and setpoints.
- Cart transmission: belt and a reported GT2 pulley with 32 teeth, mounted
  directly on the motor's 5 mm shaft (`G=1`). A 2 mm belt pitch is assumed pending verification;
  see the [pulley reference](hardware/gt2-32t-pulley.md) and
  [mechanical derivation](models/cart-pendulum.md).
- Goal: data-driven system identification and a high-performance controller. The
  controller family is open; LQR was an example, not a commitment. Motor torque
  remains the preferred candidate input.

```mermaid
flowchart LR
    P[Pendulum AMT213F-V] --> R[Waveshare USB RS-485]
    R --> PC[Linux PC: estimator and 300 Hz controller]
    PC <-->|USB| C[CANable]
    C <-->|CAN: feedback and torque setpoint| O[ODrive v3.6]
    E[Motor AMT102] --> O
    O --> M[Cart motor]
```

The ODrive handles commutation and current regulation. The PC balances the
pendulum and regulates cart motion. Reliable motor regulation does not remove
the outer loop's dependence on fresh measurements and timely commands.

## Feasibility

300 Hz means one update every **3.333 ms**. A small state estimator and LQR matrix
calculation should be comfortably within an ordinary PC's compute capacity;
measure the actual implementation. A larger optimization-based controller or
online model training would need a separate execution-time assessment.

USB buffering, operating-system scheduling, and measurement age are the main
uncertainties. Running the calculation 300 times per second does not establish
that it receives 300 fresh measurements or applies 300 timely commands.
Pendulum dimensions, actuator capability, and measured delay will determine
whether this rate gives adequate stability margins.

For Linux, prefer CANable firmware compatible with native SocketCAN, such as
candleLight supported by the exact adapter revision. CANable documents higher
performance than its serial-line path. This is a proposed configuration, not
confirmation of the installed firmware. [CANable guide](https://canable.io/getting-started.html)

## Communication budget

| Path | Planning estimate or action |
| --- | --- |
| Pendulum RS-485 | At 115200 baud, a one-byte request plus two-byte reply takes about 260 µs of serial transmission, before turnaround and USB delays. |
| CAN | At a proposed 500 kbit/s, allowing 150 bits per standard 8-byte frame, 300 commands/s plus 500 feedback frames/s consume about 24% of capacity. This is a planning allowance, not measured utilization; add heartbeat, other traffic, and retransmissions. |
| ODrive feedback | Use periodic position/velocity estimates. For firmware 0.5.6, `encoder_rate_ms` defaults to 10 ms (100 Hz); a proposed 2 ms setting requests 500 Hz. Verify actual arrival cadence. |

ODrive hardware version is not firmware version: record the installed release
and use its matching CAN definitions before configuring it. The feedback values
above come from the [0.5.6 CAN documentation](https://github.com/odriverobotics/ODrive/blob/fw-v0.5.6/docs/can-protocol.rst).

Inspect the Waveshare chip variant and driver settings. FTDI documents a default
16 ms receive latency timer for several relevant chip families, which can delay
short replies. That is nearly five controller periods. Do not assume this is the
actual setting on this adapter; measure and configure it as appropriate for its
chip and driver. [FTDI buffering guidance](https://ftdichip.com/wp-content/uploads/2024/03/AN232B_04_DataThroughput_LatencyandHandshaking.pdf)

## Model and controller candidates

Use a state such as `[cart position, cart velocity, pendulum angle, pendulum
angular velocity]`, with upright angle zero. Identify and validate the dynamics
from experiments, then compare controllers. An LQR based on the identified
upright linearization at `Ts = 1/300 s` is a proposed benchmark. Linear MPC is a
candidate when handling cart travel and torque constraints improves performance;
nonlinear control is a later option for larger motions. See the
[identification and development plan](system-identification.md).

Define the input consistently: either motor torque in N·m or cart force in N.
A force-input model needs a calibrated conversion to motor torque using the
transmission geometry and losses. Motor inertia, friction, compliance, torque
limits, and command-to-force delay still affect the plant even though ODrive
handles its electrical control. Convert motor revolutions to cart metres using
the measured transmission ratio; establish cart position reference at startup.

Cart position/velocity estimates arrive through CAN; pendulum angle arrives
through RS-485, with angular velocity estimated on the host. Timestamp both
streams and account for their differing ages in the estimator. Receiving a
packet timestamps its arrival, not the original physical measurement.

The intended startup strategy is energy-based swing-up followed by upright
balancing. Switch using a validated capture region in angle, angular velocity,
cart position, and cart velocity; matching the target energy alone is insufficient.
Use hysteresis for switching. Details are in the identification plan.
Model fitting can run offline; it does not need to finish every 3.333 ms. Any online
optimizer must be benchmarked within the remaining control-loop time budget.

## Implementation and validation plan

1. Receive sensor data independently of the periodic control task. Keep the
   newest complete, valid measurements and their timestamps; avoid accumulating
   a backlog of old feedback or commands.
2. Schedule against monotonic absolute deadlines. Bound reads and computation;
   do not place plotting, synchronous disk writes, or model training in the loop.
   Skip missed periods rather than transmitting a burst of obsolete commands.
3. Log execution time, wakeup lateness, measurement ages, read round-trip times,
   command submission times, and missed deadlines under realistic PC load.
   Inspect median, 99th/99.9th percentiles, and largest observed delays. Host send
   completion alone does not prove when ODrive applied a setpoint.
4. Include measured delay, sample holding, filtering, and observed timing
   variation in simulation before tuning physical balancing. Set acceptable
   measurement ages and deadline limits from the resulting stability margin.
5. Configure and verify ODrive's command watchdog, torque limits, cart travel
   limits, and an independent stop before powered balancing. The watchdog must
   also cover PC stalls; its timeout and stop behavior need a deliberate choice.

If scheduling measurements are inadequate, evaluate real-time scheduling and
PREEMPT_RT on Linux. PREEMPT_RT reduces scheduling latency, but does not remove
USB or device buffering. [Linux real-time documentation](https://www.kernel.org/doc/html/latest/core-api/real-time/theory.html)

Open items: ODrive firmware, CANable hardware/firmware, Waveshare chip, transmission
geometry, pendulum parameters, torque calibration, estimator design, and measured
timing distributions. No device configuration has been changed.
