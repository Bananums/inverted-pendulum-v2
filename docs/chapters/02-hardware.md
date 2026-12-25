# Hardware

The main components of the cart and pendulum, and what each one does. How they
are wired together is covered in the electrical chapter.

## Motor controller: ODrive v3.6

Runs the cart motor using field-oriented control (FOC).

::::{grid} 1 1 2 2

:::{grid-item}
:columns: 12 12 8 8

| Property | Value |
| --- | --- |
| Version | 56 V |
| Supply voltage | 12–56 V |
| Peak current | 120 A per motor |
| Continuous current | 40 A per motor (heatsink, still air) |
| Motor outputs | 2, one used |
| Connection to PC | CAN, through a CANable adapter |
| Documentation | [Getting started](https://docs.odriverobotics.com/v/0.5.6/getting-started.html) |
| Specifications | [ODrive v3.6](https://docs.odriverobotics.com/v/0.5.6/specifications.html) |
:::

:::{grid-item}
:columns: 12 12 4 4

```{image} ../figures/motor-controller-odrive-3.6.png
:alt: ODrive v3.6 motor controller
:width: 100%
```
:::
::::

## Motor encoder: AMT102-V

Measures the motor angle, which also gives the cart position.

::::{grid} 1 1 2 2

:::{grid-item}
:columns: 12 12 8 8

| Property | Value |
| --- | --- |
| Type | Incremental, quadrature |
| Supply voltage | 3.6–5.5 V |
| Accuracy | 0.25° |
| Resolution | To be checked |
| Connected to | ODrive |
| Product page | [AMT102-V](https://www.sameskydevices.com/product/motion-and-control/rotary-encoders/incremental/modular/amt102-v) |
| Datasheet | [AMT10 series (PDF)](https://www.sameskydevices.com/product/resource/amt10-v.pdf) |
:::

:::{grid-item}
:columns: 12 12 4 4

```{image} ../figures/motor-encoder-amt102-v.png
:alt: AMT102-V encoder
:width: 100%
```
:::
::::

## Pendulum encoder: AMT213F-V

Measures the pendulum angle.

::::{grid} 1 1 2 2

:::{grid-item}
:columns: 12 12 8 8

| Property | Value |
| --- | --- |
| Type | Absolute, single-turn |
| Supply voltage | 3.8–5.5 V |
| Accuracy | 0.2° typical |
| Resolution | 14 bits (16384 positions per turn) |
| Connection to PC | RS-485, through a Waveshare USB adapter |
| Product page | [AMT213F-V](https://www.sameskydevices.com/product/motion-and-control/rotary-encoders/absolute/modular/amt213f-v) |
| Datasheet | [AMT21 series (PDF)](https://www.sameskydevices.com/product/resource/amt21-v.pdf) |
:::

:::{grid-item}
:columns: 12 12 4 4

```{image} ../figures/pendulum-encoder-amt213fv.png
:alt: AMT213F-V encoder
:width: 100%
```
:::
::::

## Other components

| Component | Purpose | Part |
| --- | --- | --- |
| Cart motor | Moves the cart | To be added (5 mm shaft) |
| Belt and pulley | Turns motor rotation into cart travel | GT2, 32 teeth |
| Power supply | Powers the ODrive | To be decided |
| Brake resistor | Absorbs energy when the cart brakes | To be decided |
| CAN adapter | Connects the PC to the ODrive | CANable, version to be added |
| RS-485 adapter | Connects the PC to the pendulum encoder | Waveshare USB to RS232/485/TTL |
| PC | Runs the estimator and controller | Linux PC, model to be added |
