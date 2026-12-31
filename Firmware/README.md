# The COB's firmware

This repository contains firmware for the COB system's microcontrollers: [PlatformIO](https://platformio.org/)-based for the helpers' ATmega parts, and built with the [Raspberry Pi Pico SDK](https://github.com/raspberrypi/pico-sdk) for the Storage Card Pro's Raspberry Pi Pico 2. The VGA Card's pico9918 runs its own firmware, [Pico9918](https://github.com/visrealm/pico9918), and the ROM is [AC6502-BIOS](https://github.com/AC6502/AC6502-BIOS).

## Video card

The VGA Card's pico9918, U1, runs Troy Schrapel's [Pico9918](https://github.com/visrealm/pico9918) firmware, with BIOS 1.x. The DEV's VGA Card is this card. **The firmware has to be v1.0.3 or newer.** v1.3.0, the newest release, was tested on the VCS, which runs the same firmware. Earlier firmware sometimes clears the frame flag in the status register before the 65C02 has read it. A program that waits for that flag then loses a whole frame, so a game stalls now and then: a piece held down pauses as it falls, and a held direction stops for a moment.

1. **Check the version:** the pico9918 shows it on the screen for a moment at power-on.
2. **Update it if it's older:** download `pico9918-v1-3-0.uf2` from the [v1.3.0 release](https://github.com/visrealm/pico9918/releases/tag/v1.3.0) (SHA-256 `5763f25e27381e096d5f29d8fa2dc6bafb8b8aab77d73760c705810caf7c029f`). Hold the pico9918's BOOT button while you connect it to a computer by USB, and copy the file onto the drive that appears, `RPI-RP2`. The drive goes away when the pico9918 has taken the update. The [Pico9918 README](https://github.com/visrealm/pico9918#firmware) says more.
3. **Check the version again** at the next power-on.

The Video Card's TMS9918A needs no firmware. For BIOS 2.x, a PICO9918 PRO running AC6502-PICOVDP takes the pico9918's place on the VGA Card, set up as the AC6502-ACE firmware README's [Video card](https://github.com/AC6502/AC6502-ACE/blob/main/Firmware/README.md#video-card) section says.

## KEH Controller
[`KEH Controller/`](KEH%20Controller/)

Firmware for the ATmega1284 on the Keyboard Encoder Helper. Provides:

- Simultaneous PS/2 keyboard and 8×8 matrix keyboard scanning
- ASCII conversion with modifier key support (Shift, Ctrl)
- Buffered, debounced input handling
- Parallel I/O to the AC6502 bus via 65C22 VIA

See [Firmware/KEH Controller/README.md](KEH%20Controller/README.md) for setup and usage instructions.

## PS2 Keyboard Controller
[`PS2 Keyboard Controller/`](PS2%20Keyboard%20Controller/)

Firmware for the ATmega328p on the PS2 Helper. Provides:

- Interrupt-driven PS/2 keyboard scan code reading
- MT8808 analog crosspoint switch matrix control
- Make/break detection and extended scan code support
- Function key emulation via FN key combinations

The MT8808 closes row/column contacts in place of physical key switches, so this
card connects to the **matrix inputs of a Keyboard Encoder Helper**, not to a
65C22 VIA. The encoder does the scanning and ASCII conversion; wired straight to
a VIA the card produces nothing, as the BIOS has no matrix-scanning code.

See [Firmware/PS2 Keyboard Controller/README.md](PS2%20Keyboard%20Controller/README.md) for setup and usage instructions.

## PH Controller
[`PH Controller/`](PH%20Controller/)

Firmware for the ATmega328 on the Paddle Helper. Provides:

- Two paddles, read as 0 to 255 by timing a capacitor, as the SID does
- Their two buttons, and whether each paddle is plugged in
- Three bytes on a GPIO port, one for each request from the 65C02
- A test program for the 65C02, which shows the paddles read by the SID and by the helper

**Tested in simulation only:** no Paddle Helper has been built yet.

See [Firmware/PH Controller/README.md](PH%20Controller/README.md) for how a program reads the paddles, and for setup.

## SCP Controller
[`SCP Controller/`](SCP%20Controller/)

Firmware for the Raspberry Pi Pico 2 on the Storage Card Pro 1.1, version 1.0.1. The card answers on the bus as the Storage Card's CompactFlash card does, so the stock BIOS can use an SD card, or the card's built-in flash drive when no SD card is in. `SCP Controller.uf2` in the folder is the build to flash: hold the Pico 2's BOOTSEL button, plug it into a computer, and copy the file onto the drive that appears.

**Untested on a card.** It's tested on Pico 2 test rigs, on real SD cards and flash and through its bus, but it hasn't yet answered a real 6502: no Rev 1.1 card has been made. The ACE SD Adapter 1.1 in [AC6502-ACE](https://github.com/AC6502/AC6502-ACE) has the same circuit, and its ASDA Controller is a copy of this firmware.

See [Firmware/SCP Controller/README.md](SCP%20Controller/README.md) for what it does, flashing it safely, its USB diagnostic port and building it.
