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
range. On the cart, this corresponds to a force of about 0.37 N, which is the torque divided by
the radius of the pulley, 9.55 mm.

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

## Rail

The cart can move 77.2 cm between the two end switches. The cart was driven slowly into each
switch twice, and both times it stopped at the same place within 0.1 mm.

The distance is calculated from the turns of the motor. The pulley has 30 teeth with 2 mm between
them, so one turn moves the cart 6.0 cm. The teeth were counted, and the outer diameter was
measured to about 18.6 mm, which also fits 30 teeth.

A tape measure gives about the same distance. The rail is about 83 cm long and the cart is 6.5 cm
wide, which leaves about 76.5 cm for the cart to move.

The control program should keep the cart within the middle 80% of the rail, which is 30.9 cm to
each side of the middle. That leaves 7.7 cm at each end for braking.

The ODrive counts the position from where it started, so the ends must be found again after
every restart:

```bash
venv/bin/python tools/odrive/find_index.py
venv/bin/python tools/odrive/find_rail_ends.py
```

## Cart

The moving mass of the cart is 0.75 kg, without the pendulum. The friction is 1.3 N, and rises by
2.2 N for each m/s.

### Measurement

The cart was driven 23 cm to each side of the middle, with the pendulum removed. The speed was
raised in steps from 9 to 47 cm/s, and the acceleration from 0.5 to 3.8 m/s². The position, speed
and current were recorded all the way. The whole measurement was done twice.

### Mass and friction

The motor pushes the cart with a force of $F = K_t I / r$, where $r$ = 9.55 mm is the radius of
the pulley. The force speeds up the mass and overcomes the friction:

$$
F = M \frac{dv}{dt} + F_c \cdot \text{sign}(v) + B v + F_0
$$

Here, $M$ is the moving mass, $F_c$ is the friction that is always there, $B$ is the friction that
grows with the speed, and $F_0$ is a force that always points the same way, as from a rail that
is not level. The four numbers that fit all the data best were calculated with least squares.
The equation was averaged over pieces of 0.1 s, since the acceleration at a single moment is too
noisy.

| | First measurement | Second measurement |
| --- | --- | --- |
| Moving mass $M$ | 0.760 kg | 0.740 kg |
| Friction $F_c$ | 1.27 N | 1.26 N |
| Friction per speed $B$ | 2.18 N per m/s | 2.16 N per m/s |
| Constant force $F_0$ | 0.00 N | 0.00 N |

The moving mass is more than the weight of the cart. It includes the rotor of the motor, the
pulleys and the belt, which must also be sped up. The motor's own friction of 0.37 N is part of
the 1.3 N. Since there is no constant force, the rail is level enough to be ignored.

All the results except $F_0$ change by the same percentage as the torque constant, if that is
wrong.

### Braking distance

With the full motor current of 2.5 A, the motor pushes with 7.0 N. The table shows the highest
speed the cart can have when it leaves the 80% area, and still stop within the last 7.7 cm. These
speeds are calculated, not tested, and the 75 g pendulum is simply added to the mass.

| | Without pendulum | With pendulum |
| --- | --- | --- |
| Full motor force and friction | 1.5 m/s | 1.4 m/s |
| Motor off, friction only | 0.7 m/s | 0.6 m/s |

Above about 0.6 m/s, the cart can therefore hit the end of the rail if the motor is turned off by an
error close to the end.

### Repeating the measurement

The pendulum must be off, and the emergency stop must be within reach. The two ends come from
`find_rail_ends.py`:

```bash
venv/bin/python tools/odrive/measure_cart.py <roller end> <motor end>
venv/bin/python analysis/cart.py
```

## Pendulum

The pendulum is a hollow rod with a bolt at the end. The bolt moves the balance point further from
the pivot, so the pendulum falls more slowly and is easier to balance. A small swing takes
1.53 s, and the inertia around the pivot is 0.0183 kg m².

### Direction and zero

Hanging still is 0°, and counter-clockwise is positive, seen from the front. Moving the hanging
pendulum to the right, towards the roller end, is therefore positive. The cart is also positive to
the right.

The encoder counts the other way: its count goes down when the pendulum is moved to the right. The
sign must therefore be turned around in the program. The encoder shows 1147 of 16384 counts when the
pendulum hangs still. This number must be measured again if the pendulum or the encoder is taken
off.

### Measurement

The mass and the balance point were measured by hand:

| | |
| --- | --- |
| Mass $m$ | 75 g |
| Length from the pivot to the end | 68.5 cm |
| Distance from the pivot to the balance point, $l$ | 42 cm |

The pendulum was then held at about 90° and let go, twice from each side. The cart stood still with
the motor off, and the angle was recorded 200 times per second for one minute.

### Model of the swing

The swinging pendulum follows this equation, where $\theta$ is the angle and $\omega$ its speed:

$$
J \frac{d\omega}{dt} = -m g l \sin\theta - b \omega - T_d \cdot \text{sign}(\omega) - c \omega |\omega|
$$

Here, $J$ is the inertia around the pivot, and $m g l \sin\theta$ is the torque from gravity. The
last three terms are the friction: $b$ grows with the speed, $T_d$ is the same at all speeds, and
$c$ is the air resistance, which grows with the square of the speed.

Dividing by $J$ shows what can be learned from the angle alone:

$$
\frac{d\omega}{dt} = -\omega_0^2 \sin\theta - \frac{b}{J} \omega
- \frac{T_d}{J} \cdot \text{sign}(\omega) - \frac{c}{J} \omega |\omega|,
\qquad \omega_0^2 = \frac{m g l}{J}
$$

The mass, the balance point and the inertia all affect the movement, but only through these ratios.
The inertia comes from the same mass, and can be written as $J = m k^2$, where $k$ tells how far from
the pivot the mass is placed. The mass then cancels:

$$
\omega_0^2 = \frac{m g l}{m k^2} = \frac{g l}{k^2}
$$

Without friction, a heavier pendulum of the same shape therefore swings in exactly the same way. What
matters is where the mass is placed. The bolt at the end changes both $l$ and $k$, which is why it
makes the pendulum slower.

The swing gives $\omega_0^2$, but not $m$, $l$ and $J$ one by one. The mass and the balance point must
therefore be measured separately to find the inertia.

### Finding the numbers

The equation is simulated with a first guess for the ratios, and the simulated angle
$\theta_\text{sim}$ is compared with the measured angle $\theta$. The numbers are then adjusted until
the sum of the squared differences over all the samples is as small as possible:

$$
\min \sum_i \left( \theta_\text{sim}(t_i) + \theta_\text{zero} - \theta(t_i) \right)^2
$$

Besides the four ratios, the zero $\theta_\text{zero}$ and the angle and speed at the start are
adjusted. The comparison starts one second after the pendulum is let go, so the release itself does
not affect the result.

Each number can be found because it changes the swing in its own way:

| Number | How it shows in the swing |
| --- | --- |
| $\omega_0^2$ | How fast the pendulum swings |
| $b/J$ | Each swing becomes smaller by the same percentage |
| $T_d/J$ | Each swing becomes smaller by the same angle, which is clearest in small swings |
| $c/J$ | Large swings lose a larger percentage than small swings |

The time $T_0$ of a small swing gives $\omega_0 = 2\pi / T_0$. Large swings take longer, which the
simulation takes into account by using $\sin\theta$ instead of a simplification for small angles.

The measured mass and balance point then give the inertia, and the inertia gives the three friction
numbers from their ratios:

$$
J = \frac{m g l}{\omega_0^2}
$$

The full length of the pendulum is not used, only the distance $l$ to the balance point. The full
length can only give a rough check, by calculating the inertia of
an even rod with a small mass at the end.

### Result

| | Right 1 | Right 2 | Left 1 | Left 2 |
| --- | --- | --- | --- | --- |
| Count when hanging still | 1145.5 | 1146.9 | 1147.3 | 1147.6 |
| Time of a small swing | 1.530 s | 1.530 s | 1.530 s | 1.530 s |
| Inertia $J$ | 0.0183 kg m² | 0.0183 kg m² | 0.0183 kg m² | 0.0183 kg m² |
| Friction per speed $b$ | 515 µNm per rad/s | 559 µNm per rad/s | 503 µNm per rad/s | 451 µNm per rad/s |
| Constant friction $T_d$ | 250 µNm | 266 µNm | 326 µNm | 327 µNm |
| Air resistance $c$ | 254 µNm per (rad/s)² | 245 µNm per (rad/s)² | 258 µNm per (rad/s)² | 272 µNm per (rad/s)² |

The simulation stays within 0.5° of the measured angle through the whole minute, and the typical
error is below 0.2°. The four zeros are within 2.1 counts of each other, or 0.05°.

The time of the swing is the most accurate result. The inertia and the friction numbers are only as
accurate as the mass and the balance point, since an error in $m l$ changes all of them by the same
percentage. The friction numbers also vary more between the swings, because their effects overlap: a
little more of one can hide a little less of another. Together, they still describe the friction well.

This matters little for balancing. When the cart accelerates, the effect on the pendulum depends on

$$
\frac{m l}{J} = \frac{\omega_0^2}{g}
$$

which comes directly from the time of the swing. The mass and the balance point only decide how hard
the pendulum pushes back on the cart, and that force is small, since the cart is much heavier than the
pendulum.

### Repeating the measurement

The motor supply must be off, and the pendulum must be able to swing freely:

```bash
./bazel-bin/apps/linux/diagnostics/record_pendulum data/pendulum/<name>.csv
venv/bin/python analysis/pendulum.py data/pendulum/<name>.csv
```
