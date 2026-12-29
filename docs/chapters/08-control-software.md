# Control software

The control program reads the sensors, decides how hard the motor should push, and sends that to the
ODrive. It is built in small steps, and each step is tested on the machine before the next one is
added.

## Reading the sensors

The first version only reads. It runs 200 times per second, with the motor off. In each round, it
asks the pendulum encoder for its angle and takes the newest motor position that has arrived over CAN.

The sensors give counts, which are converted to metres and radians in one place, `core/machine`. This
is also where the directions are set, so the rest of the program does not need to know which way each
sensor counts:

| | Zero | Positive direction, seen from the front |
| --- | --- | --- |
| Cart | Where the cart stands when the program starts | To the right, towards the roller end |
| Pendulum | Hanging still | Counter-clockwise |

## State machine

The program is always in one state, which decides what it does. The states belong to four phases:

```{mermaid}
flowchart LR
    subgraph Configure
        watchdog[Check watchdog] --> rest[Wait for rest] --> index[Find index] --> ends[Find ends] --> middle[Go to middle] --> ready[Ready]
    end
    ready --> up[Swing up] --> balance[Balance] --> down[Swing down] --> up
```

| Phase | What happens |
| --- | --- |
| Configure | Checks the watchdog, and finds the zero of the pendulum, the index pulse of the motor and the two ends of the rail |
| Swing up | Swings the pendulum up, until it is close enough to the top to be balanced |
| Balance | Keeps the pendulum upright, while the cart can be moved to different places on the rail |
| Swing down | Brings the pendulum to rest quickly and smoothly |

So far, only *Check watchdog*, *Wait for rest*, *Ready* and the faults are made, and the motor is not
turned on.

The state machine is in `core/state_machine`. In each round, it gets the readings and the time, and
decides the state. It does not know where the readings come from, so it can be tested without the
machine, and the same code can be used on the ESP32 and in a simulator.

### Check watchdog

If the PC or CAN stops while the motor is running, only the watchdog in the ODrive can turn the motor
off. The program therefore checks it before anything else, each time it starts:

1. It clears any old watchdog error, and then sends nothing.
2. The ODrive must report a new watchdog error within half a second. Its limit is 0.1 seconds.
3. The program clears this error, and from then on it sends a message in every round.

An old error is not enough, since it only shows that the watchdog has worked before. If the new error
does not come, the program stops. It also stops if the ODrive reports any other error, without clearing
it.

The watchdog cannot be turned on over CAN. It is turned on and saved over USB, before the control
program is used for the first time:

```bash
venv/bin/python tools/odrive/configure.py --watchdog
./scripts/setup-linux.sh
```

An ODrive that nobody talks to then shows a watchdog error, which is normal. The calibration and
measurement scripts do not start with this error. Running `configure.py` without `--watchdog` turns the
watchdog off again, so that they can be used.

### Wait for rest

The pendulum must hang still for 2 seconds, which is longer than one swing. The middle of the counts in
this period is stored as the zero. It must be within 0.5° of the zero from the
[swing test](06-system-identification.md#direction-and-zero). Otherwise, the pendulum leans on
something or the encoder has moved, and the program stops.

### Faults

A fault can happen in any state. The program then stops, and must be started again. What the motor
should do depends on whether the motor and the cart position can still be trusted:

| | Example | Reaction |
| --- | --- | --- |
| Brake, then off | The cart is about to pass the limit, or the pendulum reading is lost | The motor brakes the cart to a standstill, and is then turned off |
| Off at once | An end switch is pressed, the ODrive has an error, or the cart position is lost | The motor is turned off |
| No contact | The PC or CAN stops | The watchdog in the ODrive turns the motor off |

The braking is added when the program starts to use the motor. These faults are
checked so far:

| Fault | Limit |
| --- | --- |
| No valid pendulum reading | 25 ms, which is 5 rounds |
| No motor position | 25 ms |
| No heartbeat from the ODrive | 100 ms |
| The ODrive reports an error | At once |
| The watchdog does not react | 0.5 s |
| The pendulum rests in the wrong place | 0.5° |

## Running the program

The program is started with:

```bash
bazel run //apps/linux:control_loop
```
