# inverted-pendulum-v2

A continuation of the inverted pendulum project, focusing on data-driven system identification, modeling, and the development of a digital twin of the physical system.

## Hardware planning

- [GT2 32-tooth pulley](docs/hardware/gt2-32t-pulley.md) — pitch terminology, working dimensions, and motor-to-cart conversion.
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

### TODO encoder setup:

Move this to the docs. The USB-RS485 converter's FTDI chip waits up to 16 ms before passing on short replies, which limits encoder reads to about 63 per second. Setting its latency timer to 1 ms gave about 800 per second, with the slowest of 5000 reads taking 2.0 ms.

Run this after each boot or replug, since the setting resets. It also makes the port readable and writable:

```bash
./scripts/setup-encoder.sh
```
