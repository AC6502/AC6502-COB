# PH Controller

Firmware for the ATmega328 on the [Paddle Helper](../../Hardware/README.md). It reads a pair of Commodore-style paddles
and their buttons, and hands them to the 65C02 as three bytes on a GPIO port.

**Tested in simulation only.** The firmware has run on a simulated ATmega328 with simulated paddles, and with an emulated
65C02 running the test program below. It hasn't run on a real chip yet, and no Paddle Helper has been built.

The other way to read paddles, through the SID, doesn't use this firmware: set the helper's jumpers to `SID`, and read
`$9819` and `$981A`.

## What a program gets

| Byte | What it is |
|---|---|
| 1st | Paddle X, 0 to 255 |
| 2nd | Paddle Y, 0 to 255 |
| 3rd | The buttons: `1010yxYX` |

In the third byte, bits 0 and 1 (`X`, `Y`) are 1 while that paddle's button is down. Bits 2 and 3 (`x`, `y`) are 1 when
that paddle is plugged in. The top four bits are always `1010`: if they aren't, no helper answered, or the program and the
helper are out of step.

**Turn each paddle all the way to its high end once after power-on.** Paddles differ, so the firmware learns how far each
one goes, and takes the furthest it has stayed as 255. Until then a paddle reaches 255 before the end of its turn.

## Reading them

A program asks for each byte with a short low pulse on `CA2` (port A) or `CB2` (port B):

1. Call the Kernal's `KBDisable`. It raises `CA2` and `CB2`, and takes the ports back from the keyboard.
2. Pull the line low and raise it again, with interrupts off so nothing stretches the pulse. It must be low for
   **16 µs at the most**: two writes to the VIA's `PCR` in a row take 6 cycles.
3. Wait **250 cycles**, then read the port.
4. Do steps 2 and 3 twice more, for the second and third bytes.
5. Call `KBEnable`. It lowers `CA2` and `CB2`, and the helper lets the port go.

This reads one byte from port A:

```asm
  php
  sei
  lda #$EC              ; CA2 low, CB2 high
  sta GPIO_PCR
  lda #$EE              ; both high
  sta GPIO_PCR
  plp
  lda #50               ; 250 cycles
@Wait:
  dec a
  bne @Wait
  lda GPIO_PORTA
```

`ReadSet` and `Ask` in [`tests/bench/Paddles.asm`](tests/bench/Paddles.asm) are the whole of it, for either port, ready to
copy. A set of three takes about 1.3 ms at 1 MHz.

- **A game that plays with paddles** can call `KBDisable` once when play starts and `KBEnable` when it ends, and read sets
  in between. The keyboard and the joysticks on the ports are off meanwhile. A pulse after the third byte starts the next set.
- **Out of step, or stopped partway?** Wait 20 ms. The helper drops an unfinished set after 10 ms, and the next pulse
  starts a new one.
- **BASIC can't make the pulse.** Its `POKE`s are too slow, so a BASIC program needs a machine-code routine, or the SID.

### Why 250 cycles

The helper answers within 10 µs. The wait is for the keyboard controller on an ACE, which shares the port. It takes each low
on `CA2` or `CB2` as its own signal to start, and has up to 100 µs to let the port go again. The BIOS waits the same 250
cycles before it reads a joystick.

## How it stays out of the way

The Paddle Helper can share a port's lines with an ACE's own keyboard controller and joysticks, so the firmware is careful:

- **The BIOS never wakes it.** The BIOS holds `CA2` and `CB2` low, and raises them to read the joysticks. The shortest low it
  makes is about 35 µs, and only a low of 16 µs or less is a request.
- **It never drives a data line high.** A 1 is a line let go, with its pull-up on, so a joystick's switch or a keyboard
  controller can't fight it.
- **It never drives `READY`,** the board's line to `CA1` or `CB1`. An ACE's keyboard controller holds that line high all the
  time, and pulling it low would set the two chips against each other. It also means the BIOS can't take a reading for a key.

## Pins

| ATmega328 | Line | What it does |
|---|---|---|
| `PD0`–`PD7` | `P0`–`P7` | The byte |
| `PB0` | `READY` | To `CA1` or `CB1`. An input: not used |
| `PB1` | `REQUEST` | From `CA2` or `CB2` |
| `PC0`, `PC1` | | Paddle X and paddle Y, from J4 and J5 |
| `PC2`, `PC3` | | The X and Y buttons |

## How it reads a paddle

A paddle is a variable resistor from 5 V to its pin, and the board has 1 nF from there to ground. The firmware empties the
capacitor, lets it go, and counts at 16 MHz until the analog comparator sees it pass the chip's 1.1 V reference. The count is
proportional to the resistance: about 1,870 for a 470k paddle at its end, and 3,975 for a 1M one. It reads both paddles
every millisecond and smooths them over about four readings.

## Building

With [PlatformIO](https://platformio.org/), in this folder:

```bash
pio run                  # .pio/build/atmega328p/firmware.hex
pio run -e atmega328     # for an ATmega328 without the P
```

[`platformio.ini`](platformio.ini) pins the compiler, so the same sources give the same `firmware.hex`.

## Programming the chip

Out of its socket, in a TL866-class programmer, with [minipro](https://gitlab.com/DavidGriffith/minipro):

```bash
pio run -e atmega328p --target upload
```

It writes the firmware, then the fuses in [`fuses.cfg`](fuses.cfg), which select the 16 MHz crystal. The lock bits aren't
written.

## Testing

**On a machine:** [`tests/bench/Paddles.prg`](tests/bench/) shows the paddles read both ways, ten times a second, by the SID
and by the helper. Load it and `RUN` it.

| Key | What it does |
|---|---|
| `P` | Changes to the other port. It starts on port A. |
| `S` | Takes 10,000 readings, then says how many were bad and the least and the most each paddle read. Leave the paddles alone meanwhile, and the two should be close. |
| `Q` | Goes back to BASIC |

`make` in that folder builds it again, with [cc65](https://cc65.github.io/).

**In simulation:** [`tests/sim`](tests/sim/) runs the built `firmware.hex` on [simavr](https://github.com/buserror/simavr)'s
ATmega328P, with the paddles, their capacitors and the 65C02's side of the port modeled around it. It checks the readings, the
timing at 1 and 2 MHz, the BIOS's own use of the port, bad contacts, and paddles that are off their marks. It needs a C
compiler and, the first time, git:

```bash
pio run && sh tests/sim/run.sh
```
