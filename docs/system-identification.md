# System identification and controller development

Status: proposed workflow. No experimental data, identified model, or controller
comparison exists yet. Hardware and timing assumptions are in the
[architecture notes](control-architecture.md).

## Objective

Use measured dynamics to build a validated digital twin and improve physical
control performance. The builder's intended architecture is energy-based swing-up
followed by an upright balancing controller, whose family remains undecided.
The initial candidate input is motor torque, with a 300 Hz estimator/controller
on the Linux PC.

Define performance before choosing an algorithm: upright angle RMS and peak
error, cart tracking error, disturbance recovery time, largest recoverable
deviation, torque effort, travel-limit margin, missed deadlines, swing-up success,
and capture time. Numerical targets
depend on the completed mechanism and remain open.

## Modeling approach

Use the [model and observer checklist](model-and-observer-checklist.md) to track
measurements, fitted parameters, uncertainty, and estimator validation.

Start with a nonlinear physics-based cart–pendulum model and fit uncertain
parameters to measurements: a grey-box model. Include transmission scaling,
friction, pendulum damping, and actuator/communication delay where supported by
the data. Measure masses and geometry independently when possible; some physical
parameters may only be identifiable as combinations.

Also fit a compact local linear state-space model around upright as a comparison.
Identification supplies a model that can support multiple controller designs.
Choose model complexity using independent validation data and the intended
operating region. [System identification workflow](https://www.mathworks.com/help/ident/gs/system-identification-workflow.html)

## Experiment sequence

1. **Characterize acquisition.** Verify units, signs, cart position reference,
   timestamps, encoder noise, latency, and saturation reporting. Log torque
   commands and, where available, ODrive current/torque estimates. A commanded
   torque is not a measurement of actual cart force.
2. **Measure pendulum motion.** With the cart held stationary, record free-decay
   motion at several initial angles to estimate pendulum dynamics and damping.
   Record how the cart is held; this experiment does not identify all coupled
   cart–pendulum dynamics.
3. **Identify driven motion near hanging down.** Apply bounded, designed inputs
   spanning relevant frequencies and amplitudes, within measured travel and
   torque limits. Record the coupled cart and pendulum response. These data can
   inform a nonlinear physical model; a local downward linear fit is not an
   upright balancing model.
4. **Refine near upright.** Use an initial stabilizing controller, then add small
   independent excitation within its tested recovery region. Fit the local
   dynamics using an approach suitable for closed-loop data. Check excitation
   and parameter identifiability; feedback and noisy states can bias a naive
   least-squares fit.

MIT's cart–pole identification example demonstrates why data from a fixed
balancing policy can be insufficient, and why added input excitation matters.
[Cart–pole identification example](https://underactuated.mit.edu/sysid.html)

Select excitation amplitudes after establishing physical limits. Each powered
experiment needs bounded duration, abort conditions, and the verified stop and
watchdog behavior described in the architecture notes.

## Data and validation

- Preserve raw measurements, request/receive times, commands, validity flags,
  limit events, and configuration metadata. Keep asynchronous streams separate
  until alignment; document interpolation, filtering, and resampling.
- Estimate velocities with a noise-aware method. Do not rely on repeatedly
  differentiating raw encoder readings to recover acceleration.
- Split training and validation by complete runs, not randomly interleaved
  neighboring samples. Use different excitation realizations and amplitudes.
- Check multi-step predictions, simulated trajectories, residual structure,
  frequency response over the control band, and sensitivity to parameter and
  delay uncertainty. One-step fit alone does not establish controller quality.
- Validate each operating region separately. A good small-angle fit does not
  establish swing-up accuracy. Keep unseen physical trials for final comparison.

## Energy swing-up and capture

Use energy shaping to approach upright, then hand over inside a validated
capture region. This hybrid structure is illustrated in
[MIT's cart–pole swing-up treatment](https://underactuated.mit.edu/acrobot.html).

With the project's angle convention (`theta = 0` upright), a useful pendulum
energy quantity, referenced to hanging down, is:

```text
E_p = 0.5 * J_p * omega^2 + m_p * g * l_c * (1 + cos(theta))
E_target = 2 * m_p * g * l_c
```

`J_p` is pendulum inertia about the pivot, `l_c` is pivot-to-center-of-mass
distance, and `omega` is angular velocity. This quantity describes pendulum
rotation relative to the pivot and gravity; it is not the full mechanical
energy of the translating cart–pendulum system.

Equal energy does not specify angle or velocity: the target energy can occur
at the bottom as kinetic energy. Use an energy-error tolerance for swing-up,
and a separate capture test involving upright angle error, angular velocity,
cart position, cart speed, and available torque/travel margin. Do not wait for
exact energy equality. Identify capture limits in the nonlinear simulator with
measured delays and limits, then validate experimentally.

Use hysteresis between entering and leaving balancing mode to prevent rapid
switching. Return to swing-up only when recovery is feasible within travel
limits; otherwise use the defined stop behavior. Check torque discontinuities
at handoff and evaluate any blending or slew limits as part of the dynamics.

The swing-up law must account for cart centering and torque saturation. A law
derived for desired cart acceleration needs a model-based conversion to force
and motor torque. Include a bounded initiation maneuver if the energy law
cannot start from exact rest. Numerical gains and thresholds remain unchosen.

Identification supports this design by estimating energy-model parameters and
losses, fitting local upright dynamics, and validating the capture region.

## Balancing-controller comparison

| Candidate | Proposed role | What justifies using it |
| --- | --- | --- |
| Identified-model LQR plus state estimator | First upright benchmark | Strong measured balancing and disturbance recovery with low computation cost |
| Linear MPC plus state estimator | Next comparison | Better behavior near torque/travel limits or during cart tracking |
| Nonlinear MPC or trajectory optimization plus tracking | Later large-motion candidate | Measurable gains for swing-up or recovery outside the linear region |

MPC incorporates predictions and constraints into an online optimization. Its
benefit must be tested against computation time and model mismatch; nominal
constraints do not guarantee physical constraint satisfaction.
[MPC overview](https://www.mathworks.com/help/mpc/gs/what-is-mpc.html)

For each candidate, use comparable estimator quality, hardware limits, initial
conditions, and disturbance trials. Evaluate in the identified simulator with
delay, sample holding, noise, and parameter variation before bounded hardware
tests. Retain a candidate only if it improves the selected metrics consistently.

Fit models and tune controllers offline initially. Runtime contains acquisition,
state estimation, controller evaluation, and command output. LQR is inexpensive;
an MPC solver needs a measured execution-time budget within the 3.333 ms period
and defined behavior on overruns or infeasibility. Add learned residual dynamics
only if validation reveals systematic errors that simpler models cannot explain.

## Next deliverable

Specify the experiment logger and record the physical parameters: cart travel,
transmission geometry, cart/pole masses, pole center of mass, approximate inertia,
and usable torque range. Then validate acquisition timing before collecting the
first free-decay dataset. No final controller choice is required for this step.
