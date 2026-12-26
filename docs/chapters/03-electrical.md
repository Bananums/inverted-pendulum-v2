# Electrical

## Wiring diagram

![Wiring diagram](../figures/wiring.drawio.svg)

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
