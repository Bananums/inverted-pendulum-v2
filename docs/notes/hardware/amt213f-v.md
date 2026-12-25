# Pendulum encoder: AMT213F-V

Status: planning; wiring and performance have not been tested on the physical build.

The encoder will measure pendulum pivot angle. The selected interface is the
[Waveshare USB TO RS232/485/TTL converter](https://www.waveshare.com/catalog/product/view/id/3629/s/usb-to-rs232-485-ttl/category/37/).
The encoder is mounted using the 8 mm bore sleeve, as confirmed by the builder.
Host computer, converter chip variant, remaining shaft dimensions, and power source remain to be recorded.

## Encoder reference

Manufacturer: Same Sky (formerly CUI Devices). The AMT213F-V is an axial-connector,
14-bit, single-turn absolute encoder kit. [Product page](https://www.sameskydevices.com/product/motion-and-control/rotary-encoders/absolute/modular/amt213f-v)

The `F` option specifies 14-bit, single-turn operation with an adjustable baud
rate. The selected 8 mm sleeve determines shaft fit and does not change angular
resolution. [Part-number and sleeve guide, datasheet p. 5](https://www.sameskydevices.com/product/resource/amt21-v.pdf#page=5)

| Property | Value |
| --- | --- |
| Position range | 0–16383 counts/revolution |
| Supply | 3.8–5.5 V; nominal 5 V |
| Current | 16 mA typical, unloaded output |
| Accuracy | 0.2° typical |
| Internal position update | 100 µs typical at 14 bits |
| Startup | 200 ms typical; keep shaft stationary |
| Interface | Half-duplex RS-485, 8N1 |
| F-variant baud rates | 115200 (kit default), 38400, 19200, 9600 |
| Default address / position request | `0x54` |

Position replies contain two bytes, low byte first, with two upper check bits and
14 position bits. Validate both check bits before extracting `word & 0x3FFF`.
Use the manufacturer's checksum definition when implementing the reader.
[AMT21 datasheet, revision 1.11, 2026-06-23, pp. 1–5](https://www.sameskydevices.com/product/resource/amt21-v.pdf)

Resolution is `360 / 16384 ≈ 0.02197°/count` (`0.0003835 rad/count`).
This quantization step is smaller than the typical accuracy; do not equate them.
Single-turn position identifies orientation modulo one revolution, so accumulated
turns would require software tracking.

## USB connection

```mermaid
flowchart LR
    P[Pendulum pivot] --> E[AMT213F-V]
    E <-->|RS-485 A/B| W[Waveshare converter]
    W <-->|USB serial| H[Host: acquisition and control software]
```

The Waveshare converter provides A+, B−, and GND terminals and automatic direction
control. Use its RS-485 interface. The host sends the AMT21 binary protocol;
RS-485 does not imply Modbus. [Waveshare specifications](https://www.waveshare.com/catalog/product/view/id/3629/s/usb-to-rs232-485-ttl/category/37/)

| Encoder pin | Function | Planned connection |
| --- | --- | --- |
| 1 | +5 V | Regulated 5 V source, selection pending |
| 2 | B | Converter B− |
| 3 | A | Converter A+ |
| 4 | GND | Converter signal GND and supply return |
| 5 | MODE | Leave disconnected |
| 6 | MCLR | Leave disconnected |

Pin numbering follows the **AMT213 connector drawing**, not cable colors or a
view of the mating plug. [Datasheet, p. 6](https://www.sameskydevices.com/product/resource/amt21-v.pdf#page=6)

Before wiring, identify pin 1 from that drawing and verify cable continuity.
Use a twisted pair for A/B. Record cable length and actual termination/biasing
before selecting resistors; converter revisions may differ.

The Waveshare wiki describes a selectable 3.3/5 V VCC output rated at 50 mA.
Treat this as a possible power source only after checking the exact converter
revision and total load, including bus loading. Select and measure **5 V** if
using it; 3.3 V is below the encoder's supply range. With an external supply,
leave converter VCC disconnected. [Waveshare VCC guidance](https://www.waveshare.com/wiki/USB_TO_RS232/485/TTL)

## Proposed angle convention

These are project proposals, pending confirmation on the assembled mechanism:

- Direct, 1:1 mounting to the pendulum pivot, with independent bearings carrying the mechanical load.
- `theta = 0` at upright; radians in software.
- Positive direction defined from a recorded viewing side.
- Keep a software zero offset initially, so raw readings remain available for diagnosis.

For raw count `c`, upright reference `c0`, and direction `s` equal to +1 or −1:

```text
theta = wrap_to_pi(s * (c - c0) * 2*pi / 16384)
```

Here `wrap_to_pi` returns an angle in `[-pi, pi)`. Estimate velocity from the
wrapped difference between successive angles and their measured time interval.
This assumes less than half a revolution between valid samples. Flag long gaps;
do not silently unwrap across missing data. Filtering must account for the delay
it introduces into feedback.

## Acquisition and timing plan

Start with 115200 baud, 8 data bits, no UART parity, one stop bit, and no flow
control, assuming the encoder retains its factory settings. Send one binary
`0x54` byte and collect exactly two response bytes with a bounded timeout.
Do not send the text `"0x54"` or append a newline. A serial read may return only
part of the reply, so software must assemble the response before decoding it.

At 115200 baud, three 8N1 characters occupy approximately
`3 * 10 / 115200 = 260 µs` on the wire. Encoder turnaround, USB buffering,
driver behavior, and host scheduling add time. This calculation is not a
guaranteed sampling rate, and the internal 100 µs update is not a host timestamp.

For system identification, log request and receive times from a monotonic clock,
raw replies, decoded counts, angle, and validity. Measure latency distribution,
sample intervals, timeouts, and checksum failures before choosing a control rate.
Decide how stale or invalid measurements stop feedback before enabling balancing.

## First bench session

1. Confirm fit of the selected 8 mm sleeve; record mounting arrangement, converter version, power source,
   cable pin mapping, and termination. Follow datasheet assembly drawings.
2. With actuation disabled, verify supply voltage and keep the shaft still during startup.
3. Read valid positions while turning slowly by hand. Check repeatability,
   rotation sign, and wraparound between 16383 and 0.
4. Record upright and hanging-down references; verify approximately half a turn
   separates them, allowing for mechanical alignment error.
5. Log stationary noise and free pendulum motion with timestamps. Measure USB
   latency and dropped reads, then choose the sampling rate and velocity estimator.

No hardware performance or closed-loop suitability has yet been established.
