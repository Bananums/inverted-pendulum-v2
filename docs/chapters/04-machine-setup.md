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

The test lasted 75 seconds in total, with no other USB adapter in use. It does not prove
that a slow reading can never happen, and should be repeated with the CAN adapter
connected:

```bash
bazel run //apps/linux:encoder_timing
```

## CAN adapter

To be added when the CANable is set up.

The ODrive's firmware is covered in [its own page](90-odrive-firmware.md).
