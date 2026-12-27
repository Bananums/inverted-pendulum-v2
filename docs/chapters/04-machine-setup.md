# Machine setup

How each device is connected to the Linux PC, and how fast and evenly it can be read.

## Pendulum encoder

The PC can read the pendulum encoder at 200 Hz with time to spare. In 15,000 readings,
the slowest took 2.02 ms of the 5 ms cycle, and none were lost or corrupted.

### Connection

The encoder is connected through the Waveshare USB to RS485 adapter. Two things need
to be handled on the PC:

- **Port name:** Linux numbers serial ports in the order they appear, so `/dev/ttyUSB0`
  may become another device when more adapters are connected. The programs use the name
  under `/dev/serial/by-id/` instead, which contains the adapter's serial number.
- **Access:** Normal users cannot open the port by default. `scripts/setup-linux.sh`
  allows it, and must be run after each boot or when the adapter has been unplugged.
  A udev rule would make this permanent, but the script is used because it is simpler.

### Read timing

To get the angle, the PC sends one byte and the encoder answers with two. At 115200 baud,
this takes about 0.27 ms on the wire. The rest of the read time comes from USB and the
adapter.

**The adapter is the bottleneck.** Its FTDI chip, by default, waits up to 16 ms for more data before
passing on a short reply. Reducing this to 1 ms makes reading more than ten times faster:

| Adapter wait | Readings per second |
| --- | --- |
| 16 ms (default) | About 63 |
| 1 ms | About 800 |

The programs request the short wait, called low latency mode, each time they open
the port.

**The loop runs at 200 Hz.** This gives 5 ms per cycle. The loop waits at most 3 ms for
the encoder, and then counts the reading as missed.

The loop was tested with the real encoder, first with the PC idle and
then with half of its CPU cores busy:

| | Idle | Busy |
| --- | --- | --- |
| Readings | 10,000 | 5,000 |
| Median read time | 1.17 ms | 1.12 ms |
| 99% of readings within | 1.97 ms | 1.95 ms |
| Slowest reading | 2.02 ms | 2.02 ms |
| Latest start of a cycle | 0.07 ms late | 0.06 ms late |
| Missed readings | 0 | 0 |
| Corrupt replies | 0 | 0 |

The load made no visible difference. With the encoder read at most 2.08 ms into the
cycle, about 2.9 ms remains for calculating and sending the motor torque.

The test lasted 75 seconds in total. It does not prove that a slow reading can never
happen. The test is repeated with [all devices in use](#all-devices-together)
at the end of this chapter.

```bash
bazel run //apps/linux:encoder_timing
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

The control loop needs a new position every 5 ms. The position is sent more often than that
because the PC and the ODrive have separate clocks. With an interval of 5 ms, some cycles
could be left without a new position. With 2 ms, there is always a recent one.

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
bazel run //apps/linux:can_timing
```

## All devices together

The control loop depends on both the pendulum encoder and the CAN adapter, and the camera
sends much more data over USB than either of them. The pendulum encoder test was therefore
repeated during the CAN test, with the camera running at 30 images per second. The table
compares it with the first test, where the pendulum encoder was used alone.

| Pendulum encoder | Alone | All devices |
| --- | --- | --- |
| Readings | 10,000 | 10,000 |
| Median read time | 1.17 ms | 1.07 ms |
| Slowest reading | 2.02 ms | 2.45 ms |
| Missed readings | 0 | 0 |
| Corrupt replies | 0 | 0 |

The slowest reading took 0.43 ms longer with all devices in use, but was still within the
3 ms limit. This shows that the PC can read both sensors at 200 Hz while the camera is
running.

The motor was not running in any of these tests. A running motor can disturb the signals in
nearby cables, so the tests must be repeated once the motor is in use.
