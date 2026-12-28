# System identification

The controller design and the digital twin both need a model of the machine, and the model
needs numbers such as masses, friction and the torque of the motor. This chapter describes how
these numbers are measured on the real machine.

The parts are measured one at a time, so that each result can be used in the next step. The
motor is measured first, without the belt. The cart, the pendulum, and finally the whole machine
follow later.

All samples are stored as `.csv` files in the `data` folder, so that the results can be
calculated again without running the machine.

## Motor

The motor was turned at steady speeds without the belt, to find its torque constant and its
friction. The torque constant is 0.0268 Nm/A, which is 8.6% higher than the value calculated from
the KV rating. The friction of the motor is about 3.5 mNm.

### Measurement

The motor held five speeds from 2 to 10 turns per second, first in one direction and then in the
other. At each speed, it was given one second to settle before the speed, current and voltage
were recorded for 3 seconds. The whole measurement was done twice.

Measuring in both directions makes it possible to separate what changes with the speed from
constant errors, such as a small offset in the voltage.

### Torque constant

The torque constant tells how much torque the motor gives per ampere. The ODrive cannot measure
torque, but the constant can be found from the voltage that the motor generates when it turns.
The same magnets cause both the torque and the voltage, so one can be calculated from the other:

$$
K_t = \frac{3}{2} \cdot \frac{E}{\omega}
$$

Here, $E$ is the generated voltage in volts and $\omega$ is the speed in rad/s. The generated
voltage is the voltage that the ODrive applies, minus the part used by the resistance of the
windings. The ODrive gives the speed $n$ in turns per second. One turn is $2\pi$ rad, so the
speed is converted with:

$$
\omega = 2\pi n
$$

The highest speed in the test, 10 turns per second, is therefore 62.8 rad/s.

```{figure} ../figures/motor-voltage.svg
:alt: Generated voltage against speed, with a fitted line and the line from the KV rating
:width: 100%

Generated voltage at each speed, from both measurements.
```

The voltage follows a straight line, and no point is more than 2.1 mV away from it. It rises by
0.1123 V for each turn per second, which gives the torque constant:

$$
K_t = \frac{3}{2} \cdot \frac{0.1123}{2\pi} = 0.0268 \text{ Nm/A}
$$

The slope of the line is used instead of a single point, so that a constant error in the voltage
does not affect the result.

| | Torque constant | Difference from the KV rating |
| --- | --- | --- |
| Calculated from the KV rating | 0.0247 Nm/A | |
| First measurement | 0.0268 Nm/A | +8.7% |
| Second measurement | 0.0268 Nm/A | +8.5% |

The measured value is now used by the ODrive, and is set in `tools/odrive/configure.py`.

The two measurements agree within 0.2%. The unexplained difference in the winding resistance in
[Motor windings](05-motor-calibration.md#motor-windings) does not matter here, since the lower
resistance gives the same torque constant.

The result depends on the ODrive's own measurements of voltage and current being correct. An
error in one of them would give the same error each time, and would not be seen by repeating the
measurement. The torque constant should therefore be compared with a measured force when the belt
is connected.

### Friction

The torque of the motor is used to change the speed and to overcome the friction:

$$
K_t \, I = J \frac{d\omega}{dt} + T_f
$$

Here, $I$ is the measured current, $J$ is the inertia of the rotor and $T_f$ is the friction
torque. At a steady speed, $d\omega/dt$ is zero, so the friction can be calculated directly from
the current:

$$
T_f = K_t \, I
$$

At 2 turns per second in the positive direction, the current was 0.133 A. This gives a friction
of 0.0268 · 0.133 = 0.0036 Nm, or 3.6 mNm.

```{figure} ../figures/motor-friction.svg
:alt: Friction torque against speed in both directions
:width: 100%

Friction torque at each speed, in both measurements. Negative speeds are the negative direction.
```

The friction is between 3.3 and 3.8 mNm, with an average of 3.5 mNm. It becomes slightly lower
at higher speed, but the change is small, and a constant value is a good approximation in this
range. On the cart, this corresponds to a force of about 0.35 N, which is the torque divided by
the radius of the pulley, 10.2 mm.

More torque is needed to start the motor than to keep it turning. In the
[torque test](05-motor-calibration.md#torque-test), the motor needed 0.3 to 0.4 A to start, which
is 8 to 11 mNm with the measured torque constant. Speeds below 2 turns per second were not
measured.

### Repeating the measurement

The belt must be disconnected, and the emergency stop must be within reach. The first command
runs the motor and stores the data, and the second calculates the results from the newest file:

```bash
venv/bin/python tools/odrive/measure_motor.py
venv/bin/python analysis/motor.py
```

The figures are made with `analysis/plot_motor.py`.
