# Machine setup

The controller runs on a Linux PC, which reads the pendulum angle and the motor position
through two USB adapters. The control loop is planned to run at 200 Hz, so new readings from
both must be available within each 5 ms cycle. This chapter describes how the adapters are
set up, and tests whether they are fast and reliable enough for this.

## Pendulum encoder

The pendulum encoder is connected to the PC through a USB to RS485 adapter, and is read once
in every cycle of the control loop. In a test with 15,000 readings, all replies arrived and
none were corrupted. The slowest reading took 2.02 ms, which is within the 3 ms that the
control loop allows for it.

### Connection

The adapter is a Waveshare USB to RS232/485/TTL, which appears as a serial port on the PC.
Linux numbers serial ports in the order they are found, so a name such as `/dev/ttyUSB0` can
belong to another device after a restart. The programs therefore use the adapter's name under
`/dev/serial/by-id/`, which contains its serial number and always stays the same.

By default, a normal user is not allowed to open the serial port. The script
`scripts/setup-linux.sh` gives access to it, and must be run after each boot and each time
the adapter has been unplugged. A udev rule would make the access permanent, but the script
is used because it is simpler.

### Reading the angle

The encoder only answers when the PC asks for a reading. The PC sends one byte, and the
encoder replies with two bytes that contain the angle and two check bits. The check bits are
used to detect corrupted replies. At 115200 baud, the three bytes take about 0.27 ms to send,
so most of the time for a reading is spent in the USB connection and the adapter.

The adapter has the largest effect. By default, its FTDI chip waits up to 16 ms for more data
before it passes on a short reply, which is longer than three whole cycles of the control
loop. The programs therefore turn on low latency mode when they open the port, which reduces
the wait to 1 ms. The adapter needs about 0.26 seconds before the new setting works, so the
programs wait 0.3 seconds before the first reading. The table shows how many readings per second this gives when the encoder is
read continuously.

| Adapter wait | Readings per second |
| --- | --- |
| 16 ms (default) | About 63 |
| 1 ms (low latency mode) | About 800 |

### Read timing

The encoder was read at 200 Hz, in the same way as in the control loop. Each cycle starts at
a fixed time and waits at most 3 ms for the reply. If the reply has not arrived by then, the
reading counts as missed, so that a slow reading does not delay the rest of the cycle. The
test was done first with the PC idle, and then with half of its CPU cores busy.

| | Target | Idle | Busy |
| --- | --- | --- | --- |
| Readings | | 10,000 | 5,000 |
| Median read time | | 1.17 ms | 1.12 ms |
| 99% of readings within | | 1.97 ms | 1.95 ms |
| Slowest reading | 3 ms | 2.02 ms | 2.02 ms |
| Latest start of a cycle | | 0.07 ms late | 0.06 ms late |
| Missed readings | 0 | 0 | 0 |
| Corrupt replies | 0 | 0 | 0 |

The results are nearly the same in both cases, which shows that other work on the PC has
little effect on the readings. The encoder was always read within 2.08 ms of the start of the
cycle. This leaves about 2.9 ms for calculating and sending the motor torque.

The two tests lasted 75 seconds in total, so they do not prove that a slow reading can never
happen. The CAN adapter and the camera were not in use, and the test is therefore repeated
with [all devices](#all-devices-together) at the end of this chapter.

The test can be repeated with:

```bash
bazel run //apps/linux/diagnostics:encoder_timing
```

## CAN adapter

The PC has a CAN adapter connected to it, and the ODrive is configured to send the motor
position every 2 ms on the CAN bus. In a 50 second test, all messages arrived. The longest
time between two position updates was 3.00 ms, which is within the 5 ms cycle of the
200 Hz control loop target.

### Connection

The adapter is a CANable, which appears as `can0` on the PC. Unlike the pendulum encoder's
adapter, it does not hold back short messages, so it needs no low latency setting.

The PC and the ODrive must use the same bus speed to understand each other. The ODrive uses
250 kbit/s by default, where a full message takes about 0.5 ms to send. The bus is therefore
set to 1 Mbit/s, which reduces this to about 0.13 ms and leaves room for more messages. The
speed is set in `tools/odrive/configure.py` for the ODrive, and in `scripts/setup-linux.sh`
for the PC.

The ODrive runs firmware 0.5.6. How to install it is described in
[ODrive firmware](90-odrive-firmware.md).

### Messages

The pendulum encoder only answers when the PC asks for a reading. The ODrive works
differently, and sends its messages by itself at fixed intervals on the bus. The interval of each
message depends on what it is used for, from the odrive [can protocol](https://docs.odriverobotics.com/v/0.5.6/can-protocol.html):

| ID | Content | Interval | Used for |
| --- | --- | --- | --- |
| `0x00a` | Motor position in encoder counts | 2 ms | Control loop |
| `0x009` | Motor position and speed | 2 ms | Control loop |
| `0x014` | Motor current | 5 ms | Actual motor torque |
| `0x017` | Supply voltage and current | 20 ms | Monitoring |
| `0x001` | State and errors | 20 ms | Monitoring |

The motor position is sent more often than the control loop needs it. The reason is
explained in [Timing of the control loop](#timing-of-the-control-loop).

Two of the messages contain the motor position, but only `0x00a` can always be used. In
firmware 0.5.6, `0x009` stays at zero until the motor has been controlled for the first time
after the ODrive starts. The control loop therefore reads the position from `0x00a`. This
position starts at zero each time the ODrive starts, since the motor encoder only measures
movement.

### Message timing

The time between messages was measured for 50 seconds. The pendulum
encoder and the camera were in use at the same time, and the motor was disconnected.

| Message | Target interval | Median interval | Longest interval | Received |
| --- | --- | --- | --- | --- |
| Motor position in counts | 2 ms | 2.00 ms | 3.00 ms | 25,001 |
| Motor position and speed | 2 ms | 2.00 ms | 3.00 ms | 25,001 |
| Motor current | 5 ms | 5.00 ms | 7.00 ms | 10,000 |
| Supply voltage and current | 20 ms | 20.00 ms | 21.00 ms | 2,500 |
| State and errors | 20 ms | 20.00 ms | 20.56 ms | 2,500 |

The number of received messages matches the configured intervals, which shows that none were
lost. Single messages arrive up to about 1 ms early or late, or 2 ms for the motor current.
This variation does not add up over time, since the average interval stays the same.

The test can be repeated with:

```bash
bazel run //apps/linux/diagnostics:can_timing
```

## All devices together

The control loop depends on both the pendulum encoder and the CAN adapter, and the camera
sends much more data over USB than either of them. The pendulum encoder test was therefore
repeated during the CAN test, with the camera running at 30 images per second. The table
compares it with the first test, where the pendulum encoder was used alone.

| Pendulum encoder | Alone | All devices | With motor running |
| --- | --- | --- | --- |
| Readings | 10,000 | 10,000 | 10,000 |
| Median read time | 1.17 ms | 1.07 ms | 1.17 ms |
| Slowest reading | 2.02 ms | 2.45 ms | 2.06 ms |
| Missed readings | 0 | 0 | 0 |
| Corrupt replies | 0 | 0 | 0 |

The slowest reading took 0.43 ms longer with all devices in use, but was still within the
3 ms limit. This shows that the PC can read both sensors at 200 Hz while the camera is
running.

A running motor can disturb the signals in nearby cables, so the test was repeated while the
motor turned at 2 to 10 turns per second in both directions, without the belt. No CAN messages
were lost, and all pendulum readings arrived.

The motor only used about 0.13 A in this test. The disturbance can increase with the current, so
the test must be repeated when the motor moves the cart.

## Timing of the control loop

The tests above use three time limits: a cycle of 5 ms, a wait of at most 3 ms for the
pendulum encoder, and a motor position every 2 ms. This section explains how they were chosen
and how they fit together. The control loop is not built yet, so this is the plan for it.

Each cycle consists of these steps:

| Time in the cycle | Step |
| --- | --- |
| 0 ms | Ask the pendulum encoder for a reading |
| 3 ms at the latest | Receive the reply, or count the reading as missed |
| Right after | Take the newest motor position that has arrived |
| Right after | Calculate the motor torque and send it to the ODrive |
| 5 ms | Start the next cycle |

### Cycle time

A cycle of 5 ms gives a control loop at 200 Hz. A shorter cycle would let the controller react
sooner, but would leave less time for a slow reading and for the calculation. The tests show
that both sensors can be read at this rate with time to spare. Whether it is fast enough to
balance the pendulum must be confirmed in simulation and on the real system.

### Pendulum encoder

The control loop stands still while it waits for the pendulum encoder, so this wait uses time
from the cycle. The limit of 3 ms is above the slowest reading in the tests, which took
2.45 ms, and leaves at least 2 ms for the rest of the cycle. A lower limit would reject
readings that are only a little slow, while a higher limit would leave less time for
calculating and sending the torque.

### Motor position

The control loop does not wait for the motor position. The ODrive sends it by itself, and the
loop takes the newest one that has arrived. The interval therefore uses no time from the
cycle, but decides how old the position can be.

The PC and the ODrive have separate clocks, so their timing slowly drifts apart. If the
position was also sent every 5 ms, some cycles would be left without a new one. With an
interval of 2 ms, there is a new position in every cycle, and it is at most about 3 ms old.
Sending it less often would give older positions without freeing any time in the cycle.

The motor position is taken after the pendulum encoder has replied. The two readings are then
as close to each other in time as possible, which makes it easier to estimate how the cart and
the pendulum move together.
