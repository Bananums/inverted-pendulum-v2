# ODrive firmware

How to update the ODrive v3.6 (56 V).

## Firmware

`firmware/` holds version 0.5.6 in two formats:

| File | Use |
| --- | --- |
| `ODriveFirmware_v3.6-56V.elf` | Original file from the [official release](https://github.com/odriverobotics/ODrive/releases/tag/fw-v0.5.6) |
| `ODriveFirmware_v3.6-56V.hex` | Converted from the `.elf`, since `odrivetool` 0.5.4 only reads `.hex` |

The `.hex` was made with:

```bash
arm-none-eabi-objcopy -O ihex ODriveFirmware_v3.6-56V.elf ODriveFirmware_v3.6-56V.hex
```

To check that the files are undamaged:

```bash
(cd tools/odrive/firmware && sha256sum -c SHA256SUMS)
```

## Update the firmware

Disconnect the motor first, and keep the power and USB connected until the update is done.
Run the commands from the project folder.

1. Erase the old settings, so they are not carried over. Start `venv/bin/odrivetool`, run
   this, and leave with Ctrl+D:

   ```python
   odrv0.erase_configuration()
   ```

   `odrv0 disappeared` is normal, since the ODrive restarts. See
   [Lost access after a restart](#lost-access-after-a-restart) if you want to keep using
   `odrivetool` before flashing.

2. Flash the firmware. Give the file name, because `odrivetool dfu` alone does not find
   version 0.5.6. Answer `y` if it warns that the firmware is older; it cannot read the
   version from a file.

   ```bash
   sudo venv/bin/odrivetool dfu tools/odrive/firmware/ODriveFirmware_v3.6-56V.hex
   ```

3. Run `./scripts/setup-linux.sh`, start `venv/bin/odrivetool` and check the version. It
   should be `(0, 5, 6, 0)`:

   ```python
   odrv0.fw_version_major, odrv0.fw_version_minor, odrv0.fw_version_revision, odrv0.fw_version_unreleased
   ```

If the update fails, see [ODrive's guide](https://docs.odriverobotics.com/v/0.5.6/odrivetool.html#troubleshooting).

## Set up an erased ODrive

All settings are in `configure.py`, so no backup of the ODrive is needed. Only the encoder offset
has to be measured again. The motor turns during the calibration, so the belt must be off:

```bash
venv/bin/python tools/odrive/configure.py
./scripts/setup-linux.sh
venv/bin/python tools/odrive/calibrate.py
```

Answer `yes` to all steps in `calibrate.py`, and to saving the results. Saving restarts the
ODrive, so the index pulse must be found once more before the motor is ready:

```bash
./scripts/setup-linux.sh
venv/bin/python tools/odrive/find_index.py
```

The same two commands are used after every normal restart, also with the belt on. The cart then
moves up to 6.4 cm, so place it near the middle first.

## Lost access after a restart

The ODrive restarts when you erase or save its settings, or update its firmware. Linux then
resets the USB permission, and `odrivetool` shows:

```text
Could not open USB device: -3
```

Leave `odrivetool` with Ctrl+D, then allow access again and start it:

```bash
./scripts/setup-linux.sh
venv/bin/odrivetool
```

The cable does not need to be unplugged. Flashing is not affected, since it uses `sudo`.
