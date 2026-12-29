# Cart drive: GT2 30-tooth pulley

Status: the builder counted 30 teeth and expects 2 mm belt pitch. The measured outer
diameter, about 18.6 mm, fits this. The pulley was first reported as having 32 teeth.
Use 2 mm as the working value; the exact part specification has not been verified.
The pulley is mounted directly on the motor's 5 mm diameter shaft (`G=1`),
as confirmed by the builder.

## What GT2 specifies

GT2 identifies a synchronous belt/tooth-profile family. It does not universally
mean 2 mm pitch: Gates lists PowerGrip GT2 products in multiple pitches.
Pitch is the distance between neighboring tooth centers along the belt's pitch
line. [Gates belt identification chart](https://navigates-ws.gates.com/Images/ProductReferences/Gates%20Belt%20ID%20Chart.pdf)

## Working dimensions

| Quantity | Value | Basis |
| --- | --- | --- |
| Teeth, `N` | 30 | Counted by builder |
| Belt pitch, `p` | 2 mm | Working assumption, consistent with builder expectation |
| Belt travel per pulley revolution, `Np` | 60 mm | Calculated assuming 2 mm pitch |
| Pitch diameter, `Np/pi` | 19.099 mm | Calculated assuming 2 mm pitch |
| Pitch radius, `r = Np/(2*pi)` | 9.549 mm | Calculated assuming 2 mm pitch |
| Motor-to-pulley reduction, `G` | 1 | Direct mounting confirmed by builder |
| Motor shaft diameter / nominal mating pulley bore | 5 mm | Builder reports direct mounting on a 5 mm shaft |
| Belt width, pulley material, fastening method | Unknown | Record actual part specification |

The pitch diameter describes the belt's pitch-line circle. It is distinct from
the pulley tooth outside diameter and the flange diameter. Neither outside
diameter needs to be measured to compute nominal travel once pitch and tooth
count are known.

The 5 mm motor shaft is separate from the pendulum encoder's 8 mm sleeve.

## Conversion for the model and ODrive feedback

Assume a rigid belt drive with no slip and a cart clamped to the moving belt.
Use the confirmed direct drive, `G = motor speed / pulley speed = 1`.
Choose motor sign to match positive cart motion.
For motor position `n_m` in revolutions and speed `dot(n_m)` in revolutions/s:

```text
x - x0 = 0.060 * (n_m - n_m0)          [metres]
v      = 0.060 * dot(n_m)               [metres/second]
```

These numeric conversions assume 2 mm pitch. The confirmed direct drive means one
motor revolution corresponds to 60 mm of cart travel. Apply the calibrated sign
if positive motor rotation moves the cart in the opposite direction.

For ideal equivalent drive force from motor-generated torque:

```text
F = tau_motor / r
  ≈ 104.72 * tau_motor                  [newtons, torque in N·m]
```

This is a geometric conversion, not a force rating. Actual response includes
rotating inertia, friction, belt compliance, and torque limits. Keep the force
and reflected-inertia conventions consistent with the
[cart–pendulum derivation](../models/cart-pendulum.md).

## Verification when the hardware is available

1. Confirm pitch from the belt/part marking or supplier specification. As a
   physical check on a straight belt, 10 tooth intervals should span 20 mm for
   2 mm pitch (measure from one tooth center to the eleventh).
2. Record belt width, pulley material, and fastening method on the 5 mm shaft.
3. Check cart displacement over a known fraction of a motor revolution within
   available travel. Repeat in both directions to reveal backlash or slip.

No hardware motion or dimensional measurement has been performed for this note.
