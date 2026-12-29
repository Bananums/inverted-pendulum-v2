# Motor calibration

The controller balances the pendulum by commanding a motor torque. The ODrive can only turn
such a command into the right current if it knows the electrical properties of the motor, and
how the motor encoder is positioned relative to the magnets. This chapter describes how both
were measured, and how the motor was tested before the belt is connected.

The calibration only describes the motor itself. How the cart and the pendulum respond to a
force, such as their mass and friction, is measured later in a separate system
identification. That work depends on this one, because the torque must be known before the
response to it can be measured.

The belt was disconnected during the whole calibration, so that the shaft could turn freely.

## Settings

The ODrive needs some values that it cannot measure by itself. They are set in
`tools/odrive/configure.py` and stored on the ODrive.

| Setting | Value | Reason |
| --- | --- | --- |
| Pole pairs | 7 | The motor has 14 magnets |
| Torque constant | 0.0268 Nm/A | Measured, see [Torque constant](06-system-identification.md#torque-constant) |
| Current limit | 2.5 A | Keeps the torque low during the first tests |
| Calibration current | 2.5 A | Same as the current limit |
| Encoder resolution | 8192 counts per turn | AMT102-V |
| Brake resistor | 2 ohm | Takes up the energy when the motor slows down |

The torque constant gives the relation between current and torque. At the limit of 2.5 A, the
motor gives about 0.067 Nm, which will be a force of about 6.6 N on the cart through the
pulley. During the calibration and the tests in this chapter, the torque constant was set to
0.0247 Nm/A, which is calculated from the motor's 335 KV rating. It was replaced when the
measured value was ready.

## Motor windings

The ODrive controls the current by adjusting the voltage over the windings. To do this
accurately, it needs their resistance and inductance. It measures both by sending current
through the motor while it stands still, which is heard as a beep.

The measurement was done 10 times in a row, to see how much it varies.

| Measurement | Resistance | Inductance |
| --- | --- | --- |
| 1 | 0.1370 ohm | 30.38 µH |
| 2 | 0.1370 ohm | 30.38 µH |
| 3 | 0.1369 ohm | 30.38 µH |
| 4 | 0.1369 ohm | 30.36 µH |
| 5 | 0.1371 ohm | 30.37 µH |
| 6 | 0.1372 ohm | 30.37 µH |
| 7 | 0.1372 ohm | 30.35 µH |
| 8 | 0.1371 ohm | 30.35 µH |
| 9 | 0.1370 ohm | 30.34 µH |
| 10 | 0.1371 ohm | 30.34 µH |
| **Average** | **0.1371 ohm** | **30.36 µH** |
| **Standard deviation** | **0.0001 ohm (0.07%)** | **0.015 µH (0.05%)** |

The 10 measurements are nearly identical, and the resistance does not rise from the first to
the last, so the measurement itself did not heat the windings noticeably. Two single
measurements done earlier gave about 0.128 ohm, which is 7% lower. The cause of this
difference is not known. It can be the temperature of the windings, the position of the shaft,
or the connection between the motor and the ODrive.

The averages are set in `tools/odrive/configure.py` and saved on the ODrive, so the windings
do not have to be measured at every startup. The resistance changes with temperature, by about
0.4% per °C, but this has little effect on the torque. The ODrive measures the actual current
and adjusts the voltage until it is correct, and only uses the saved values to tune this
control.

The low resistance means that 2.5 A only needs about 0.3 V when the motor stands still. The
supply voltage is 19.6 V, so there is plenty left for when the motor turns.

The 10 measurements can be repeated with the command below, which does not save anything:

```bash
venv/bin/python tools/odrive/measure_windings.py
```

## Motor encoder

To give torque, the current must be placed correctly relative to the magnets on the rotor.
The ODrive uses the motor encoder for this, and must know the offset between the encoder's
zero and the magnets. With a wrong offset, the motor would give less torque, or turn the wrong
way.

### Encoder offset

The ODrive finds the offset by turning the motor slowly with a rotating magnetic field, which
the rotor follows. The motor turns a little more than one turn one way and then back, while
the ODrive compares the encoder with the position of the field.

This also tests the settings. The ODrive reports an error if the distance measured by the
encoder differs by more than 2% from what the number of pole pairs and the encoder resolution
should give. No errors were reported, which confirms that the two settings fit together. The
encoder was also found to count in the same direction as the motor's own positive direction.

### Index pulse

The motor encoder only measures movement, so its count starts at zero wherever the shaft is
when the ODrive starts. An offset measured from this point is lost at every restart. Repeating
the measurement each time is not a good solution, because it would move the cart about 73 mm
each way once the belt is connected, and friction in the cart could affect the result.

The encoder also has an index output, which gives one pulse per turn at a fixed place. When
the offset is measured from this pulse, it stays the same after a restart and can be saved.
The saved offset is 5294 counts.

A new calibration can give a very different number that means the same. The motor has 7 pole
pairs, so the magnetic field repeats itself 7 times per turn, or every 8192 / 7 = 1170 counts.
Offsets that differ by a multiple of this are equally good.

The motor must still find the pulse once after each restart. It turns slowly in one direction
until the pulse arrives, which takes at most one turn. With the belt connected, this
corresponds to 60 mm of cart movement, so the cart needs this much free space before the
search starts.

This was tested by restarting the ODrive and searching for the pulse, without measuring the
offset again. The pulse was found, and the ODrive then used the saved offset and reported that
the encoder was ready.

By default, the ODrive uses 10 A for this search. It is therefore set to 2.5 A in
`tools/odrive/configure.py`, and the speed is reduced to 0.29 turns per second. The search has
no limit of its own and continues until the pulse is found. The calibration script stops it
after 8 seconds.

## Repeating the calibration

The calibration must be repeated if the motor, the motor encoder or the wires between the
motor and the ODrive are changed. The belt must be disconnected, and the emergency stop must
be within reach.

The windings are measured first. The new averages are written into `tools/odrive/configure.py`,
which saves them on the ODrive:

```bash
venv/bin/python tools/odrive/measure_windings.py
venv/bin/python tools/odrive/configure.py
scripts/setup-linux.sh
```

The index search and the encoder offset are then done with the calibration script. It skips
the windings, since they are already saved:

```bash
venv/bin/python tools/odrive/calibrate.py
```

The script asks before each step that moves the motor, and before it saves the results.
Saving restarts the ODrive, so `scripts/setup-linux.sh` must be run afterwards. The settings
and any errors can be shown without moving the motor:

```bash
venv/bin/python tools/odrive/get_configuration.py
```

## Torque test

The motor was given a small torque in each direction, to check that it turns the right way and
gets the current that it is asked for. Each push lasted one second, followed by one second with
zero torque. Without the belt, almost nothing holds the motor back, so the ODrive reduced the
torque as the speed came close to a limit of 2 turns per second. The commanded current is
therefore lower on average than the 0.4 A that the test asked for.

| Push | Commanded current | Measured current | Difference | Movement | Highest speed |
| --- | --- | --- | --- | --- | --- |
| Positive 1 | +0.166 A | +0.164 A | -0.003 A | +1.56 turns | +1.92 turns/s |
| Negative 1 | -0.165 A | -0.161 A | +0.003 A | -1.56 turns | -1.88 turns/s |
| Positive 2 | +0.167 A | +0.163 A | -0.004 A | +1.57 turns | +1.86 turns/s |
| Negative 2 | -0.154 A | -0.153 A | +0.001 A | -1.62 turns | -1.83 turns/s |
| Positive 3 | +0.152 A | +0.150 A | -0.001 A | +1.62 turns | +1.86 turns/s |
| Negative 3 | -0.162 A | -0.158 A | +0.004 A | -1.58 turns | -1.86 turns/s |

The motor turned the right way each time, and the measured current was within 0.004 A of the
commanded current on average. The speed stayed below the limit, and the motor came to rest after
the torque was set to zero.

A single current reading has more noise than the currents in this test. The ODrive was
therefore set to average the readings over about 12 ms. This only affects the reported value,
and not how the motor is controlled.

The test does not show how much torque the motor gives, since the ODrive only measures current.
The torque constant is therefore measured separately, in
[System identification](06-system-identification.md#torque-constant).

### Smallest torque that moves the motor

A current of 0.2 A did not turn the motor, 0.3 A turned it in only one direction, and 0.4 A
turned it in both. The motor without the belt therefore needs about 0.3 to 0.4 A to start,
which is about 0.008 to 0.011 Nm. The value probably depends on the position of the shaft,
since the magnets hold it more strongly in some positions than in others.

This matters for the controller, because smaller corrections than this may not move the cart.
The belt and the cart add more friction, so it must be measured again when they are connected.

The test can be repeated with the command below. The index search must be done first if the
ODrive has restarted.

```bash
venv/bin/python tools/odrive/test_torque.py 0.4
```

## Watchdog test

If the PC or the CAN connection fails, the motor must not continue with the last command it
received. The ODrive has a watchdog for this, which turns the motor off when no CAN message has
arrived for 0.1 seconds.

The watchdog was tested with fault injection. The motor was turned at 1 turn per second with
commands over CAN, and the USB cable of the CAN adapter was then pulled out. The watchdog timed
out and the motor stopped, so the test passed.

The scripts turn on the watchdog by themselves while they use the motor. For the control program over
CAN, it must be turned on permanently, see [Check watchdog](08-control-software.md#check-watchdog).

The test can be repeated with:

```bash
venv/bin/python tools/odrive/test_watchdog.py
```

## Emergency stop test

The mains button on the power supply is used as the emergency stop. It was tested by pressing it
while the motor was turning at 1 turn per second. The motor lost power and stopped, so the test
passed.

After an emergency stop, the ODrive has restarted. `scripts/setup-linux.sh` and the index search
must therefore be run again before the motor can be used.
