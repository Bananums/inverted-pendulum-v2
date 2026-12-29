# Electrical

## Wiring diagram

Choose what runs the controller:

::::{tab-set}
:class: platform-toggle

:::{tab-item} PC
:sync: pc

Each cable has a number, used in the instructions below. Click the diagram to see it
full size.

```{image} ../figures/wiring.drawio.svg
:alt: Wiring diagram with numbered cables
:width: 100%
```

:::

:::{tab-item} ESP32
:sync: esp32

**Not tested yet.** This is the planned wiring for the
[Waveshare ESP32-S3-RS485-CAN](https://www.waveshare.com/esp32-s3-rs485-can.htm). The
version with an external antenna, `-U`, is wired the same way. Click the diagram to see
it full size.

```{image} ../figures/wiring-esp32.drawio.svg
:alt: Planned wiring diagram with the ESP32 board and numbered cables
:width: 100%
```

The instructions further down are for the PC setup. Cables 1, 2, 3, 6 and 9 are the
same here. These are different:

| Cable | ESP32 setup |
| --- | --- |
| 4. CAN | CAN_H and CAN_L go to the ESP32 board. It has no CAN ground terminal, so the ODrive's CAN GND is left unconnected. Set the board's CAN jumper to 120R |
| 5. Pendulum encoder | Blue and white go to RS485 A+ and B-. Brown and black go to 5V and GND on the ODrive's M1 encoder pins. Leave the RS485 jumper off 120R |
| 7. USB | Powers the ESP32 board and connects it to the PC during development |
| 8. 19.5 V, later | Replaces cable 7 when the code is finished. Connect it after the fuse but before the emergency stop |

**Never connect cables 7 and 8 at the same time.** It can damage the board, and it joins
the PC's ground to the motor side.

**To be tested:** CAN and RS485 run without a ground wire here. Check for lost or invalid
messages with the motor disabled before relying on it.

:::
::::

## Connecting the cables

You need a multimeter and a small screwdriver. The numbers match the diagram. The
order does not matter, as long as everything is off.

**Before you start**

- Switch off the power supply and unplug all USB cables from the PC. Keep them off
  until the first power-up below.
- Match wires by the **label** printed next to each pin, not by position. The pin
  order can differ between two connectors.
- Tug each wire gently after tightening its screw. It should not move.

**1. Brake resistor (2 Ω, 50 W).** Connect its two wires to the two AUX terminals on the ODrive.
Either way round works. It gets hot in use, so keep it away from plastic and wires.

**2. Cart motor.** Connect the three motor wires to the ODrive terminals M0 A, B and C.
Any order works, because the ODrive finds the direction during calibration. Do not
use M1.

**3. Motor encoder.** Connect the five wires to the M0 encoder pins on the ODrive.
Two of the labels differ:

| Encoder (AMT102-V) | ODrive M0 | Purpose |
| --- | --- | --- |
| 5V | 5V (not 3.3V) | Power |
| G | GND | Ground |
| A | A | Position |
| B | B | Position |
| X | Z | One pulse per turn |

All four small switches on the encoder should be off. This gives 2048 pulses, or
8192 counts, per turn.

**4. CAN.** Connect CAN_H to CAN_H, CAN_L to CAN_L and GND to GND, between the CANable
and the ODrive. The CANable's terminals are marked H, L and G. Then turn on the 120 Ω termination at both ends, as described
in [CAN termination](#can-termination).

**5. Pendulum encoder.** Set the switch on the Waveshare adapter to **5 V**. Connect
the four wires:

| Wire | Encoder (AMT213F-V) | Waveshare adapter |
| --- | --- | --- |
| Brown | 1 (+5 V) | TTL VCC |
| Black | 4 (GND) | TTL GND (not RS485 GND) |
| Blue | 3 (A) | RS485 A+ |
| White | 2 (B) | RS485 B- |

Leave encoder pins 5 (MODE) and 6 (MCLR) unconnected. They are only used by the
manufacturer's programming tool.

**6. Power.** Connect V- to DC- on the ODrive. Connect V+ through the fuse and the
emergency stop to DC+. Check twice that plus goes to plus, since reversed power can
destroy the ODrive.

**7 and 8. USB for the Waveshare adapter and the CANable.** These go straight to the PC.

**9. ODrive USB, for setup only.** Connect the ODrive to the PC **through the USB
isolator**, never directly. Without it, the motor supply and the PC can share a ground
path, which can damage both. Unplug it once the ODrive is set up.

(can-termination)=
## CAN termination

A CAN bus needs a 120 Ω resistor between CAN_H and CAN_L at each end of the cable.
Without them, signals reflect back along the cable and messages can be lost. The
CANable and the ODrive are the two ends here, and both have the resistor built in. It
only needs to be turned on.

| Board | How to turn it on |
| --- | --- |
| CANable Pro v1.0 | Fit the jumper cap over both pins of header J4, next to the green terminal and the resistor marked R120 |
| ODrive v3.6 | On switch SW1, move the left slider up to `CAN 120R`. Keep the right slider up at `RUN` |

### Where to find them

The boards are drawn from above. The numbers are the cable numbers from the wiring
diagram. Click a drawing to see it full size.

**ODrive v3.6.** Turn the board so the DC terminal is at the bottom.

```{image} ../figures/odrive-top-view.drawio.svg
:alt: ODrive v3.6 from above, with the terminals, pins and 120 ohm switch marked
:width: 100%
```

**CANable Pro v1.0.** Turn the board so the green terminal is at the top.

```{image} ../figures/canable-top-view.drawio.svg
:alt: CANable Pro v1.0 from above, with the terminal and 120 ohm jumper marked
:width: 70%
```

### Check it with a multimeter

Turn the power off, unplug all USB cables, and leave
the CAN cable connected. Measure the resistance between CAN_H and CAN_L:

| Reading | Meaning |
| --- | --- |
| About 60 Ω | Correct: both resistors are on |
| About 120 Ω | Only one resistor is on, or a CAN wire is loose |
| Much higher, or no reading | Neither resistor is on |
| Close to 0 Ω | CAN_H and CAN_L are shorted together |

## First power-up

**Pendulum encoder**

1. Unplug the pendulum encoder from its cable.
2. Plug the Waveshare adapter (cable 7) into the PC.
3. Measure at the encoder plug: pin 1 should be about +5 V relative to pin 4. If it
   is negative or above 5.5 V, do not connect the encoder.
4. Unplug the adapter, connect the encoder, and plug the adapter in again.

**ODrive**

1. Disconnect the three motor wires (cable 2) and the ODrive USB (cable 9).
2. Use the lab supply, set to 19.5 V with a current limit of about 0.5 A.
3. Turn it on. If the current reaches the limit, turn it off and check the wiring.
4. Measure between DC+ and DC- on the ODrive. It should be about 19.5 V.
5. Connect the ODrive USB and check that `odrivetool` finds it without errors.
6. Turn the power off before connecting the motor wires.

Do not run the motor until the fuse and emergency stop are fitted and the ODrive's
current limits and brake resistor are configured.

## Pendulum encoder wiring

[www.waveshare.com/catalog/product/view/id/3629/s/usb-to-rs232-485-ttl/category/37](https://www.waveshare.com/catalog/product/view/id/3629/s/usb-to-rs232-485-ttl/category/37/)

Amt213f-v is connected the following way: (left side amt213f-v, middle 4 core wire, right waveshare usb to rs485)

- 1 (+5v) - brown wire - TTL (VCC - flipped to 5v)
- 2 (B) - white wire - RS485 -B
- 3 (A) - blue wire - RS485 +A
- 4 (GND) - black wire - TTL GND (not RS485 GND, see below)
- 5 - disconnected - none
- 6 - disconnected - none

## Why the encoder uses TTL GND

The encoder was first grounded to RS485 GND and did not respond. Measuring the
converter with a multimeter, with the switch set to 5 V, showed why:

| From | To | Measured |
| --- | --- | --- |
| RS485 GND | TTL VCC | 0.02 V |
| TTL GND | TTL VCC | 5.09 V |
| TTL GND | RS485 A+ | 4.96 V |
| TTL GND | RS485 B- | 0.25 V |

There is no usable supply between TTL VCC and RS485 GND, so the encoder was not
powered properly. TTL VCC and TTL GND give the expected 5 V, within the encoder's
3.8–5.5 V range.

The data lines also read correctly relative to TTL GND: A+ is about 4.7 V above
B-, as expected when the RS485 bus is idle. The encoder therefore takes both power
and ground from the TTL terminals, and only A and B go to the RS485 terminals.
RS485 GND is left unconnected and should not be bridged to TTL GND.

With this wiring, the encoder answered at 115200 baud, and all 5000 readings in a
test had valid checksums.

## Extension: end switches

The end switches are an addition to the wiring above and are not part of the main
diagram. They are the last line of defence: if the cart reaches an end of the rail,
the ODrive turns the motor off by itself, without help from the PC.

There is no room for the cart to pass a switch, so a switch is only pressed when the
cart is already at the hard stop. The switches therefore do not prevent a collision.
They only keep the motor from pushing on after one. Braking the cart before it gets
there is the job of the control program, which has to keep it within the middle 80% of
the rail.

Each switch sits on a small board with three wires:

| Wire | Purpose | Switch 1 (motor end) | Switch 2 (roller end) |
| --- | --- | --- | --- |
| Green | Signal | GPIO 7 | GPIO 8 |
| Red | Power | 3.3V (not 5V) | 3.3V (not 5V) |
| Black | Ground | GND | GND |

The cable of switch 2 is lengthened with a three-wire extension, and its colours do
**not** match the colours of the switch:

| Switch 2 | Extension | ODrive |
| --- | --- | --- |
| Green | Black | GPIO 8 |
| Red | White | 3.3V |
| Black | Red | GND |

At the ODrive, the red wire of the extension is therefore ground, and the black wire
is the signal.

All six wires go to the ODrive. Turn the power off and unplug the ODrive USB before
connecting them.

### How the switches work

Each switch connects the signal to 3.3V when it is free, and to GND when it is
pressed. The ODrive therefore reads 1 when the switch is free and 0 when it is
pressed. A pull-down inside the ODrive pulls the signal to 0 when nothing is
connected to it, so a loose signal or 3.3V wire should count as a pressed switch and
stop the motor.

The ODrive names the switches after its own direction, where the position increases
towards the motor:

| Switch | Place | Name in the ODrive | Error when pressed |
| --- | --- | --- | --- |
| 1 | Motor end (left) | `max_endstop` | `MAX_ENDSTOP_PRESSED` |
| 2 | Roller end (right) | `min_endstop` | `MIN_ENDSTOP_PRESSED` |

Left and right are seen from the front, with the pendulum hanging in front of the
table. Either switch turns the motor off, whichever way the cart is moving. Pulses
shorter than 5 ms are ignored, so that electrical noise does not stop the motor. The
settings are in `tools/odrive/configure.py`.

:::{note}
The ODrive reports the right error for each switch when it is pressed by hand. Loose
wires and stopping a moving cart are not tested yet, so the switches cannot be relied
on.
:::
