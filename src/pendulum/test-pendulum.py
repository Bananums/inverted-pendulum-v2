import serial, time
with serial.Serial("/dev/ttyUSB0", 115200, timeout=0.1) as s:
    time.sleep(0.5)
    for _ in range(100):
        s.reset_input_buffer()
        s.write(b"\x54")
        r = s.read(2)
        if len(r) != 2:
            print("no/short reply:", r.hex())
        else:
            w = int.from_bytes(r, "little")
            ok = (w & 0xAAAA).bit_count() % 2 == 1 and (w & 0x5555).bit_count() % 2 == 1
            c = w & 0x3FFF
            print(f"raw=0x{w:04x} valid={ok} counts={c} angle={c * 360 / 16384:.2f} deg")
        time.sleep(0.1)
