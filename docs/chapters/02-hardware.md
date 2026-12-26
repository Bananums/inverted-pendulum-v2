# Hardware

The main components of the cart and pendulum, and what each one does. How they
are wired together is covered in the electrical chapter.

## Motor controller

**ODrive v3.6**: Runs the cart motor using field-oriented control (FOC).

::::{grid} 1 1 2 2

:::{grid-item}
:columns: 12 12 8 8

| Property           | Value                                                                          |
| ------------------ | ------------------------------------------------------------------------------ |
| Version            | 56 V                                                                           |
| Supply voltage     | 12–56 V                                                                       |
| Peak current       | 120 A per motor                                                                |
| Continuous current | 40 A per motor (heatsink, still air)                                           |
| Motor outputs      | 2, one used                                                                    |
| Connection to PC   | CAN, through an MKS CANable Pro adapter                                        |
| Documentation      | [Getting started](https://docs.odriverobotics.com/v/0.5.6/getting-started.html) |
| Specifications     | [ODrive v3.6](https://docs.odriverobotics.com/v/0.5.6/specifications.html)      |

:::

:::{grid-item}
:columns: 12 12 4 4

![ODrive v3.6 motor controller](../figures/motor-controller-odrive-3.6.png)

:::
::::

## Cart motor

**Mitoot 5008 335KV**: Moves the cart through the belt and pulley.

::::{grid} 1 1 2 2

:::{grid-item}
:columns: 12 12 8 8

| Property        | Value                                                          |
| --------------- | -------------------------------------------------------------- |
| Type            | Brushless outrunner, three-phase                               |
| Speed constant  | 335 rpm/V                                                      |
| Torque constant | About 0.0247 N·m/A (calculated as 8.27 / KV)                  |
| Supply voltage  | 2–6S LiPo (25.2 V maximum)                                    |
| Size            | 58 × 32 mm                                                    |
| Weight          | About 145 g                                                    |
| Shaft diameter  | 4 mm, with a printed 4 mm to 5 mm coupler                      |
| Pole pairs      | 7 (14 rotor magnets)                                           |
| Maximum current | To be checked; planned ODrive limit 2.5 A                      |
| Connected to    | ODrive                                                         |
| Product page    | [Mitoot 5008](https://www.aliexpress.com/item/33027956173.html) |

:::

:::{grid-item}
:columns: 12 12 4 4

![Mitoot 5008 335KV motor](../figures/motor-mitoot5008.png)

:::
::::

## Motor encoder

**AMT102-V:** Measures the motor angle, which also gives the cart position.

::::{grid} 1 1 2 2

:::{grid-item}
:columns: 12 12 8 8

| Property       | Value                                                                                                             |
| -------------- | ----------------------------------------------------------------------------------------------------------------- |
| Type           | Incremental, quadrature                                                                                           |
| Supply voltage | 3.6–5.5 V                                                                                                        |
| Accuracy       | 0.25°                                                                                                            |
| Resolution     | To be checked                                                                                                     |
| Connected to   | ODrive                                                                                                            |
| Product page   | [AMT102-V](https://www.sameskydevices.com/product/motion-and-control/rotary-encoders/incremental/modular/amt102-v) |
| Datasheet      | [AMT10 series (PDF)](https://www.sameskydevices.com/product/resource/amt10-v.pdf)                                  |

:::

:::{grid-item}
:columns: 12 12 4 4

![AMT102-V encoder](../figures/motor-encoder-amt102-v.png)

:::
::::

## Pendulum encoder

**AMT213F-V:** Measures the pendulum angle.

::::{grid} 1 1 2 2

:::{grid-item}
:columns: 12 12 8 8

| Property         | Value                                                                                                            |
| ---------------- | ---------------------------------------------------------------------------------------------------------------- |
| Type             | Absolute, single-turn                                                                                            |
| Supply voltage   | 3.8–5.5 V                                                                                                       |
| Accuracy         | 0.2° typical                                                                                                    |
| Resolution       | 14 bits (16384 positions per turn)                                                                               |
| Connection to PC | RS-485, through a Waveshare USB adapter                                                                          |
| Product page     | [AMT213F-V](https://www.sameskydevices.com/product/motion-and-control/rotary-encoders/absolute/modular/amt213f-v) |
| Datasheet        | [AMT21 series (PDF)](https://www.sameskydevices.com/product/resource/amt21-v.pdf)                                 |

:::

:::{grid-item}
:columns: 12 12 4 4

![AMT213F-V encoder](../figures/pendulum-encoder-amt213fv.png)

:::
::::

## CAN adapter

**MKS CANable Pro v1.0:** Connects the PC to the ODrive.

::::{grid} 1 1 2 2

:::{grid-item}
:columns: 12 12 8 8

| Property        | Value                                                                                                         |
| --------------- | ------------------------------------------------------------------------------------------------------------- |
| Type            | USB to CAN, isolated                                                                                          |
| Isolation       | 2.5 kV RMS, signal and power (ADM3053)                                                                        |
| Microcontroller | STM32F072                                                                                                     |
| CAN type        | Classical CAN, up to 1 Mbit/s (no CAN FD)                                                                     |
| Termination     | 120 Ω, enabled with a jumper                                                                                 |
| CAN terminals   | CAN_L, CAN_H and isolated GND                                                                                 |
| Firmware        | candleLight (appears as `can0` on Linux)                                                                    |
| Product page    | [MKS CANable Pro](https://www.aliexpress.com/item/1005008096206934.html)                                       |
| Schematic       | [Makerbase GitHub](<https://github.com/makerbase-mks/CANable-MKS/tree/main/Hardware/MKS%20CANable%20Pro-V1.0>) |

:::

:::{grid-item}
:columns: 12 12 4 4

![MKS CANable Pro v1.0 adapter](../figures/canable-pro-v1.0.png)

:::
::::

## Other components

| Component       | Purpose                                 | Part                                                    |
| --------------- | --------------------------------------- | ------------------------------------------------------- |
| Belt and pulley | Turns motor rotation into cart travel   | GT2, 32 teeth                                           |
| Power supply    | Powers the ODrive                       | 19.5 V, 65 W (planned); 350 W lab supply for validation |
| Brake resistor  | Absorbs energy when the cart brakes     | To be decided                                           |
| RS-485 adapter  | Connects the PC to the pendulum encoder | Waveshare USB to RS232/485/TTL                          |
| PC              | Runs the estimator and controller       | Linux PC, model to be added                             |
