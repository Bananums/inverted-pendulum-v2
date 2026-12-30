# inverted-pendulum-v2

A continuation of the inverted pendulum project, focusing on data-driven system identification, modeling, and the development of a digital twin of the physical system.

## Machine setup

See [Machine setup](docs/chapters/04-machine-setup.md) for how the devices connect to the Linux PC, and the encoder timing results.

## Hardware planning

- [GT2 30-tooth pulley](docs/notes/hardware/gt2-30t-pulley.md) — pitch terminology, working dimensions, and motor-to-cart conversion.
- [Cart–pendulum model derivation](docs/models/cart-pendulum.md) — pendulum, belt-driven cart, and their coupled dynamics.
- [Model and observer checklist](docs/model-and-observer-checklist.md) — quantities to measure, experiments, uncertainty, and estimator design.
- [System identification and controller development](docs/system-identification.md) — experiments, model validation, and controller comparison.
- [Control architecture and 300 Hz target](docs/control-architecture.md) — Linux host, proposed torque interface, ODrive, and timing validation.
- [Pendulum encoder: AMT213F-V](docs/hardware/amt213f-v.md) — specifications, Waveshare USB connection, angle conventions, and initial measurements.

### TODO styling:

1. Logo and browser icon: a simple pendulum-on-a-cart drawing above the title, and in the browser tab. It probably does the most for the least work.
2. Front page: a photo or video of the real pendulum, a short intro, and links to the chapters.
3. Fonts: a different one for headings, or for everything.
4. Headings and tables: for example, accent-coloured chapter titles and clearer table headers.

### Odrive tool

Run the odrive tool from the venv:

venv/bin/odrivetool

venv/bin/python tools/odrive/calibrate.py

### Dashboard

Run from venv, it defautls to using 0.0.0.0:8080

./scripts/setup-linux.sh                      # gives access to the camera
venv/bin/python apps/dashboard/server.py

### Validate that the usb controllers are not sharing:

lsusb -t

The camera should have its own controller going directly to the cpu.

### steps in short

- calibrate motor     → we can command a torque
- test the motor      → small torque, belt off: right direction and size?
- belt on             → torque becomes force on the cart
- identify the system → how the cart and pendulum respond to that force
- design controller   → uses those numbers, tested in simulation first
- balance

### check:

- core/state_machine
- core/machine
- apps/linux/pole_cart/main.cpp
