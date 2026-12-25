# Model and observer checklist

Status: planning. Mechanical parameters and timing distributions below are not
yet measured. Known hardware and the 300 Hz target are recorded in the
[architecture](control-architecture.md); the experiment sequence is in the
[identification plan](system-identification.md).

The first model should cover rigid cart–pendulum dynamics, the effective motor
torque-to-cart-force response, friction, measurement behavior, and transport
delay. Add complexity when independent validation exposes a consequential error.

For every measured or fitted quantity, record: value, SI unit, uncertainty or
tested range, method, dataset ID, hardware/configuration revision, and conditions
such as temperature and belt tension. Mark estimates separately from measured
values. Use parameter ranges as well as a nominal model in controller tests.

## 1. Coordinates and physical geometry

| Determine | Units | How to establish it |
| --- | --- | --- |
| Cart origin, positive travel direction, and reference/homing procedure | m | Mark a physical reference and check measured displacement |
| Upright angle zero, positive rotation, wrap convention | rad | Mechanical alignment and slow rotation; retain raw counts |
| Positive motor command direction | sign | Small bounded movement; reconcile with cart/angle coordinates |
| Usable cart travel and operating margins | m | Measure mechanism and stopping room |
| Motor-turns-to-cart-travel conversion | m/rev | Measure several known displacements in both directions |
| Transmission type, pulley radius/screw lead, reduction ratio | m, dimensionless | Measure hardware and verify against displacement data |
| Pole length and center of mass distance from pivot, `l_c` | m | Measure length and locate center of mass; these are different quantities |
| Rail inclination and pendulum motion plane | rad | Measure alignment; investigate out-of-plane motion if visible |

## 2. Mass and inertia

| Determine | Units | How to establish it |
| --- | --- | --- |
| Translating cart assembly mass, excluding pole | kg | Weigh all parts translating with the cart, including moving attachments |
| Pole assembly mass, including parts rotating with it | kg | Weigh pole, attached weights, and relevant pivot hardware |
| Pole inertia about pivot, `J_p` | kg·m² | Start with geometry/CAD; refine using free-decay period and known mass/center of mass |
| Reflected motor/pulley/transmission inertia | kg equivalent or kg·m² | Estimate from parts or identify effective acceleration response |

Use one consistent inertia convention. If starting from inertia about the center
of mass, `J_p = J_com + m_p*l_c^2`. Do not count reflected rotating inertia both
as an effective cart mass and as a separate inertia contribution.

For small oscillations around hanging down with a fixed pivot and weak damping,
`T ≈ 2*pi*sqrt(J_p/(m_p*g*l_c))`. The period alone identifies a parameter ratio;
it does not independently identify mass, center of mass, and inertia. Independent
measurements reduce ambiguity. Do not assume a uniform rod if weights or hubs
change its mass distribution.

## 3. Actuator and transmission response

| Determine | Units | Experiment or record |
| --- | --- | --- |
| Command meaning, sign, torque constant, configured control/input modes | N·m, N·m/A | Save ODrive configuration and firmware; verify calibration |
| Effective cart force per commanded motor torque | N/(N·m) | Fit bounded motion with known mass and losses; check both directions |
| Torque response delay and rise time | s | Excite with bounded inputs; compare motion and available current feedback |
| Positive/negative torque and current limits | N·m, A | Record configuration and observed clipping |
| Speed-dependent available torque and braking behavior | N·m versus rad/s | Check within the intended operating range; log bus voltage and limits |
| Input filters, slew limits, held-setpoint behavior | s, N·m/s | Configuration plus response measurements |
| Backlash, compliance, slip, or belt tension effects, if significant | m, N/m, N·s/m | Reversal and frequency-response experiments |

An ideal transmission with travel-per-motor-angle `k_x` gives force `tau/k_x`.
Real losses and inertia modify the response. Commanded torque and ODrive's
current-derived torque estimate are not independent measurements of cart force.
If a lumped command-to-motion model is adequate, detailed electrical motor
parameters need not be identified initially.

The motor encoder measures motor motion. Belt slip or flexibility can make this
differ from cart motion; an observer cannot reconstruct arbitrary slip reliably
without sufficient independent information. Validate the rigid-transmission
assumption using an external displacement reference if needed.

## 4. Losses and changing conditions

| Determine | Units | Experiment |
| --- | --- | --- |
| Cart viscous friction | N·s/m | Fit motion over several velocities |
| Cart Coulomb friction and breakaway force | N | Slow reversals and bounded starts in both directions |
| Pendulum viscous damping | N·m·s/rad | Free-decay envelopes at several amplitudes |
| Pendulum pivot stiction/Coulomb friction | N·m | Low-amplitude decay and stopping behavior |
| Position-dependent drag, cable force, cogging | N or N·m | Repeat motions over different cart/motor positions |
| Temperature, wear, load, and supply dependence | tested ranges | Repeat selected trials after warmup and configuration changes |

Start with simple friction terms. Add low-speed nonlinear friction, aerodynamic
drag, or flexible modes only if the residuals and application justify them.
Free-decay tests with the cart fixed cannot identify all coupled dynamics.

## 5. Sensors and communication

| Determine | Method |
| --- | --- |
| AMT213F-V angle zero, scale, repeatability, and mounting error | Stationary records and known-angle checks; resolution is not accuracy |
| AMT102 configured counts/revolution and motor position reference | Record encoder/ODrive settings; verify travel conversion and startup behavior |
| ODrive position/velocity estimator bandwidth and delay | Record configuration and compare dynamic measurements |
| Noise, outliers, quantization, and correlations | Stationary and moving datasets; characterize both operating regimes |
| Actual RS-485 and CAN update rates | Timestamp complete valid responses and measure intervals |
| Command-to-actuation and measurement-to-host delays | Combine host records with device/bus timing measurements where available |
| USB buffering, jitter, dropouts, reordering/backlogs | Log distributions under representative PC load |
| Controller execution, deadline misses, and command holding | Instrument the real 300 Hz process |

Host reception time is not necessarily measurement time, and completion of a
send call does not prove actuation. Record what each timestamp actually means.
Do not assume constant delay if the data show substantial timing variation.

ODrive position and velocity estimates share encoder information. If both are
used by the observer, account for correlated errors and filtering; do not treat
them as independent perfect sensors. At the encoder, calibrate geometric angle
offsets separately where possible rather than assigning all mismatch to noise.

## 6. Observer design

An observer predicts the current state using inputs and dynamics, then corrects
that estimate from measurements. EKF and UKF are nonlinear candidates; a linear
Kalman filter is a useful local upright benchmark.
[Prediction/correction overview](https://www.mathworks.com/help/control/ug/extended-and-unscented-kalman-filter-algorithms-for-online-state-estimation.html)

Initial candidate state:

```text
z = [cart position, cart velocity, pendulum angle, pendulum angular velocity]
```

Determine the following before implementation:

- Measurement equations: which actual signals measure each state, with what
  scale, offset, delay, and uncertainty?
- Observability: can those signals distinguish the proposed states over the
  operating region and motion? Check this again whenever adding states.
- Initialization: cart reference, angle calibration, initial velocities, and
  initial uncertainty. Verify restart behavior in both hanging and upright poses.
- Process noise `Q`, measurement noise `R`, and initial covariance `P0`: derive
  initial estimates from data, tune on separate runs, and check consistency.
  Observer `Q/R` have different meanings from LQR cost weights with those names.
- Timing: predict using elapsed time and held inputs; correct when a new valid
  measurement arrives. Handle delayed samples explicitly. Do not repeatedly
  count one cached measurement as new evidence at every 300 Hz tick.
- Angle wrapping: calculate angular measurement differences across ±pi correctly.
- Outliers and gaps: reject invalid packets, monitor measurement age, increase
  uncertainty during prediction-only operation, and define a loss-of-confidence response.
- Compute budget: benchmark prediction, correction, and controller together.

A possible extension is one slowly varying **cart-force disturbance** state,
for example `dF_next = dF + process_noise`. It may represent residual drag,
small rail inclination, or an unknown load. Start with one justified extension;
test observability and distinguishability before also estimating pivot torque,
sensor bias, actuator lag, or physical parameters. Multiple unknown causes can
produce similar measurements.

State correction does not itself update physical model parameters or apply a
compensating force. Disturbance compensation requires the controller to use the
estimate, with limits and validated bandwidth. Online parameter adaptation is a
separate design choice. An aggressively tuned observer can amplify noise or
mistake timing errors for forces; fast correction is not automatically better.

## 7. Acceptance tests

| Test | What it establishes |
| --- | --- |
| Independent full-run validation datasets | Generalization beyond fitting data |
| Multi-step prediction and rollout without measurement correction | Predictive quality of the plant model |
| Observer replay on recorded inputs and measurements | Innovation behavior, robustness, and execution timing |
| Simulation with known hidden states and varied parameters | State-estimation error under explicit modeled uncertainty |
| External measurement where practical | Physical checks of velocity, angle, and cart position estimates |
| Swing-up/capture and upright disturbance trials | Whether model and observer support the actual control task |
| Delay, noise, and parameter sweeps | Sensitivity and limits of the validated operating region |

Inspect innovations (measured minus predicted output), their bias and temporal
structure, and uncertainty consistency. Residuals that depend on speed, position,
direction, or input can indicate missing dynamics. Account for feedback and the
chosen identification method when interpreting residual/input correlations.
[Residual analysis](https://www.mathworks.com/help/ident/residual-analysis.html)

A good measurement-corrected trace can hide poor model predictions. Validate
model rollouts and observer estimates separately. Simulation is also not an
independent physical reference when simulator and observer share the same errors.
Complexity and fitted parameters need independent validation; excessive model
order can increase uncertainty and overfitting.
[Model estimation guidance](https://www.mathworks.com/help/ident/ug/troubleshooting-models.html)

## First measurements to collect

1. Cart assembly mass; pole assembly mass, total length, and center of mass.
2. Usable cart travel; transmission dimensions and measured travel per motor turn.
3. Angle/cart reference conventions; ODrive and encoder configuration snapshots.
4. Stationary sensor logs and communication timing logs.
5. Pendulum free-decay trials at several initial angles with the cart fixed.
6. Bounded cart motion in both directions, then coupled-motion identification.

Numerical acceptance thresholds should follow the desired balance error, recovery
behavior, travel/torque limits, and measured timing. No parameter values or
observer gains have been assigned yet.
