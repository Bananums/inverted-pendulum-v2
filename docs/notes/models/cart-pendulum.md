# Cart–pendulum model derivation

Status: initial analytical model, with parameters to be measured or identified.
The builder reports a GT2 pulley with 32 teeth. A 2 mm belt pitch is a working
assumption to verify from the part specification. Direct mounting on a 5 mm
motor shaft is confirmed by the builder, so the reduction ratio is `G=1`.

The [pulley reference](../hardware/gt2-32t-pulley.md) records the working
dimensions, GT2 naming clarification, and motor-feedback conversion.

We can derive and identify the pendulum and motor/cart subsystems separately.
The completed torque-driven model must include their mutual mechanical coupling.

## Assumptions and conventions

Start with a horizontal rigid rail, a rigid pendulum moving in one vertical
plane, and a taut belt with no slip or flexibility. The pivot translates with
the cart. Use effective friction terms; add compliance or additional dynamics
only when validation requires them.

| Symbol | Meaning | Unit |
| --- | --- | --- |
| `x`, `v`, `a` | Cart position, velocity, acceleration; positive right | m, m/s, m/s² |
| `theta`, `omega`, `alpha` | Pendulum angle, angular velocity, angular acceleration | rad, rad/s, rad/s² |
| `m` | Complete pendulum mass | kg |
| `l` | Pivot-to-pendulum-center-of-mass distance | m |
| `J` | Pendulum moment of inertia about pivot | kg·m² |
| `M_c` | Translating cart assembly mass, excluding pendulum | kg |
| `M` | Cart mass plus equivalent reflected rotating inertia, excluding pendulum | kg |
| `g` | Gravitational acceleration | m/s² |
| `tau_p(omega)` | Signed resisting pivot torque | N·m |
| `f_c(v)` | Signed resisting cart/transmission force | N |
| `F` | Equivalent motor drive force before modeled losses/inertia | N |

Choose `theta = 0` upright and positive angle leaning toward positive `x`.
The proposed viewing-side convention must be matched to the encoder sign during
calibration. With vertical position positive upward, the pole center of mass is

$$
x_p=x+l\sin\theta,\qquad y_p=l\cos\theta.
$$

`J = J_com + m*l²`; do not replace `l` with full pole length. For example, a
uniform slender rod of length `L` pivoted at one end has `l=L/2` and `J=mL²/3`.
Actual hubs and added weights must be included in the measured parameters.

## 1. Pendulum with prescribed cart motion

First consider cart acceleration `a(t)` to be a known input. Differentiating the
center-of-mass coordinates gives

$$
\dot x_p=v+l\omega\cos\theta,\qquad
\dot y_p=-l\omega\sin\theta.
$$

Including rotation about the center of mass, pendulum kinetic and potential
energies are

$$
T_p=\tfrac12 m v^2+mlv\omega\cos\theta+\tfrac12 J\omega^2,
\qquad V_p=mgl\cos\theta.
$$

Apply the Euler–Lagrange equation for angle, with generalized resisting torque
`-tau_p(omega)`. The intermediate derivatives are

$$
\frac{\partial (T_p-V_p)}{\partial\omega}=mlv\cos\theta+J\omega,
\qquad
\frac{\partial (T_p-V_p)}{\partial\theta}
=-mlv\omega\sin\theta+mgl\sin\theta.
$$

The velocity cross terms cancel when taking the time derivative, giving

$$
\boxed{J\alpha=mgl\sin\theta-ml a\cos\theta-\tau_p(\omega)}.
$$

This is a nonlinear two-state model driven by cart acceleration:

$$
\dot\theta=\omega,\qquad
\dot\omega=\frac{mgl\sin\theta-ml a\cos\theta-\tau_p(\omega)}{J}.
$$

For the first fit, try viscous pivot damping `tau_p = b_p*omega`, with `b_p >= 0`.
Small-angle motion near upright with a fixed cart then has
`alpha ≈ (mgl/J)*theta - (b_p/J)*omega`, so gravity destabilizes upright as expected.
Around hanging down, writing `theta=pi+delta`, gravity gives the restoring term
`-(mgl/J)*delta`. A rightward cart acceleration at upright produces negative
angular acceleration, consistent with the pivot moving under the pole.

The pendulum energy used by the swing-up controller is

$$
E_p=\tfrac12 J\omega^2+mgl(1+\cos\theta),\qquad
\dot E_p=-ml a\omega\cos\theta-\tau_p(\omega)\omega.
$$

Thus cart acceleration can add or remove pendulum energy depending on swing
phase. This energy excludes the cart/pivot translation; the complete system
energy is given below.

For identification, fixed-cart free-decay data set `a=0`. Driven tests require
known or estimated cart motion. Avoid obtaining `a` by naively differentiating
noisy position twice; fit trajectories or use a suitably filtered estimate with
its delay accounted for. Known mass/geometry help resolve parameter ratios.

## 2. Motor and belt-driven cart without pendulum

Let `N` be pulley teeth, `p` belt pitch in metres per tooth, and
`G = motor angular speed / pulley angular speed`. This build uses direct drive,
so `G=1`; the equations retain `G` to show how the conversion is derived.
Use pitch radius, not the outside radius of the pulley:

$$
r=\frac{Np}{2\pi},\qquad
\kappa=\frac{r}{G},\qquad x-x_0=\kappa(\phi_m-\phi_{m,0}).
$$

Travel per motor revolution is `Np/G`. For the reported `N=32` and assumed
`p=0.002 m`, belt travel is **64 mm per pulley revolution**, with pitch radius
**10.186 mm** and pitch diameter **20.372 mm**. The confirmed direct drive also
gives **64 mm per motor revolution**. Outside diameter is not needed
for this calculation. GT2 alone does not universally establish pitch; confirm
the part specification. [Gates pitch families](https://www.gates.com/content/dam/gates/home/knowledge-center/resource-library/catalogs/poly-chain-gt-carbon-drive-design-manual-en.pdf)

Virtual work for an ideal rigid transmission gives equivalent drive force

$$
F=\frac{\tau_a}{\kappa}=\frac{G\tau_a}{r}.
$$

Here `tau_a` is the motor-generated torque after electrical response and limiting,
before accelerating the rotating parts represented below. It is not necessarily
equal to the PC command at that instant. Transmission losses are represented by
`f_c`; do not also subtract the same loss through an efficiency factor.

For equivalent rotating inertia `J_eq` referred to the motor shaft,

$$
M=M_c+\frac{J_{eq}}{\kappa^2}.
$$

With the pendulum removed, the cart equation is

$$
\boxed{M a=F-f_c(v)}.
$$

A first friction model is `f_c=b_c*v`. Identify low-speed breakaway and sliding
friction if this fails to describe reversals. Static friction may require a
different treatment at zero velocity. Load-dependent friction can change when
the pole is installed, so revalidate this fit on the assembled system.

Start by treating the torque response as fast relative to mechanical motion,
then measure that assumption. If necessary, identify a delay and first-order
response such as `T_a * dot(tau_a) + tau_a = sat(tau_cmd(t-d_a))`. This is a
candidate approximation, not an established description of the ODrive. Include
it as an extra state only if the data justify it.

## 3. Connect the subsystems through the pivot reaction

The pendulum center of mass has horizontal acceleration

$$
\ddot x_p=a+l\alpha\cos\theta-l\omega^2\sin\theta.
$$

The horizontal force from the cart on the pole is therefore
`H=m*ddot(x_p)`. The pole applies the opposite force to the cart:

$$
M a=F-f_c-H.
$$

Combining this with the pendulum equation produces

$$
\boxed{(M+m)a+ml\cos\theta\,\alpha-ml\sin\theta\,\omega^2=F-f_c},
$$

$$
\boxed{ml\cos\theta\,a+J\alpha=mgl\sin\theta-\tau_p}.
$$

These accelerations must be solved together at each evaluation of the model:

$$
\begin{bmatrix}
M+m & ml\cos\theta\\
ml\cos\theta & J
\end{bmatrix}
\begin{bmatrix}a\\\alpha\end{bmatrix}
=
\begin{bmatrix}
F-f_c+ml\sin\theta\,\omega^2\\
mgl\sin\theta-\tau_p
\end{bmatrix}.
$$

Use a linear solve in software. For positive `M`, `m`, `l` and physical
`J >= m*l²`, the determinant `(M+m)*J - (ml*cos(theta))²` is positive.
The continuous state derivative is `[v, a, omega, alpha]` for state
`[x, v, theta, omega]`. The model remains nonlinear throughout swing-up;
upright linearization for a controller is a later step.

Prescribing cart acceleration is useful for the pendulum submodel. For the
torque-driven full system, prescribing acceleration from the unloaded cart
equation would omit the pole's reaction and give incorrect dynamics.

## Consistency and identification checks

The complete mechanical energy is

$$
E=\tfrac12(M+m)v^2+mlv\omega\cos\theta
+\tfrac12J\omega^2+mgl\cos\theta.
$$

The coupled equations imply

$$
\dot E=Fv-f_c(v)v-\tau_p(\omega)\omega.
$$

With zero input and losses, energy is conserved. Passive friction removes
energy. This identity, the gravity signs near both equilibria, and the
cart-acceleration sign provide checks for a future simulation implementation.

Identify the pendulum first with fixed-cart and prescribed-motion experiments;
identify the drive with the pole removed or with its motion explicitly modeled.
Finally, validate the coupled equations on held-out experiments with the complete
assembly. Physical masses, inertias, and losses have not been assigned values.

The Euler–Lagrange expressions were checked numerically against finite
differences of the Lagrangian at 100 synthetic states. The coupled energy-balance
identity was also checked at 100 synthetic states. These checks support algebraic
consistency; they do not validate the physical model against this hardware.

The derivation uses the standard cart–pole mechanics described in
[MIT Underactuated Robotics](https://underactuated.mit.edu/acrobot.html), with a
rigid-body pole, pivot losses, reflected drive inertia, and this project's
upright-zero angle convention. MIT's cited example uses a downward-zero angle,
so its gravity signs cannot be copied without transforming coordinates.
