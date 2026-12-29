# The stock BIOS against the controller

These tests run the real BIOS ROMs on a 65C02 emulator on the Mac, with the controller's core answering at IO 4
(`$8C00`), as the Storage Card's CompactFlash card does on a real machine. The BIOS boots, probes for storage, and
takes BASIC commands typed at its serial console: `SAVE`, `LOAD`, `DIR`, `DEL`, `DISK`, `FORMAT`, `BSAVE` and
`BLOAD`. Nothing in the BIOS is changed or stubbed.

```sh
cmake --preset host && cmake --build --preset host && ctest --preset host
ctest --preset host -R bios -V      # with the table of busy times
```

## The machine

`machine.c` is an AC6502 just big enough for the BIOS:

- a W65C02 (vrEmu6502);
- 32 KB of RAM and the 32 KB ROM;
- an R6551 serial card at IO 5 (`$9000`) for the console, which sends typed bytes only while the BIOS holds RTS
  low, at 19,200 baud;
- the controller at IO 4.

Every other slot is empty and reads as open bus, the last byte on the bus, as a real board's does. The BIOS's probe
relies on that to tell an empty slot from a card.

The controller is the firmware's own `core/` code, on models of its media: an SD card in RAM, and a NOR chip that
keeps the chip's rules (programming only clears bits, erasing a 4 KB sector sets it to `$FF`). A job's cost on a
medium is in microseconds, and the machine counts it in 6502 cycles at its clock, 1 or 2 MHz. So the BIOS's
timeouts, which are counted in cycles, run out when they would on a real machine.

| Media timing | Read a sector | Write a sector | Page program | 4 KB erase |
|---|---|---|---|---|
| SD typical | 0.8 ms | 3 ms | | |
| SDHC worst (the SD specification's limits) | 100 ms | 250 ms | | |
| SDXC worst | 100 ms | 500 ms | | |
| Flash typical (W25Q128JV datasheet) | about 0.21 µs a byte | | 0.4 ms | 45 ms |
| Flash worst | about 0.21 µs a byte | | 3 ms | 400 ms |

Power-on is 250 ms for the RP2350's start, plus the time an SD card in the slot takes to start, up to the
firmware's 1.2 s wait. The 250 ms is pessimistic on purpose: on the bench a Pico 2 took 54.5 ms from reset to the
firmware's first instruction (`tests/bench/README.md`).

## The tests

- `test_bios` runs every case on one ROM, at 1 MHz and 2 MHz, and ends with the table of busy times against the
  BIOS's wait. That wait is 65,536 polls. BIOS 1.x takes 13 cycles a poll, so it waits 852 ms at 1 MHz and 426 ms at
  2 MHz; BIOS 2.3 takes 25, so 1,638 ms and 819 ms. The test tells them apart by the ROM's file name. CTest runs it on
  both ROMs (`bios_1.9`, `bios_2.3.0`).
- `cffs_interop.py` checks the disk format against [cffs](https://github.com/AC6502/AC6502-CFFS), whose images are the
  format's reference. An image cffs writes is read through the BIOS, and files the BIOS saves, on the SD card and
  on the built-in drive, list and extract with cffs. CTest runs it when `cffs` and Python 3 are on the PATH
  (`cffs_1.9`, `cffs_2.3.0`).
- `bios_cli` runs the machine from the command line, for trying things by hand:

  ```sh
  build/host/tests/bios/bios_cli tests/bios/roms/BIOS-2.3.0.bin '10 PRINT "HI"' 'SAVE "HI"' 'DIR'
  ```

## On a rig: the real media, the real bus

With `--rig`, the controller is the core on a Pico 2 instead (`rig.c`, over the USB serial port). The rig's console
command `serve` takes the 6502's register reads and writes from the Mac, in the binary protocol of
`rp2350/serve_protocol.h`. Writes stream without waiting, and a read of the data register fetches the rest of the
sector in one round trip, so a run of both ROMs takes seconds.

- On the **media rig** (`pico2-media`), the core answers from the real SD card and flash, the worker on core 1 as
  on the board. A test hook hides the card, as if it were pulled. The tests that don't depend on the models'
  timing run there, and end with the real media's longest busy times:

  ```sh
  build/host/tests/bios/test_bios tests/bios/roms/BIOS-2.3.0.bin --rig auto
  python3 tests/bios/cffs_interop.py --cli build/host/tests/bios/bios_cli --rom tests/bios/roms/BIOS-2.3.0.bin --rig auto
  ```

  `bios_cli` takes `--rig`, `--no-card`, `--put FILE` (an image onto the medium, through the controller) and
  `--get FILE` (the medium back into a file).
- On the **loopback rig** (`pico2-loopback`), each access is played as a bus cycle through the PIO bus, at
  `--bus-mhz` 1 or 2 timing, on its RAM disk. It has no card slot, so the SD card's cases are left out.
  `--for SECONDS` repeats the cases for that long.

Each status read waits on the link, so the BIOS's own timeouts, counted in cycles, run far longer on a rig than on
a machine. The busy times are the controller's measurements, compared with the waits above by hand.

Leave an SD card in the media rig's slot. The tests format each disk they use first, since the media may hold
anything.

## The ROMs

The two BIOS versions the boards run, copied from [AC6502-BIOS](https://github.com/AC6502/AC6502-BIOS) (MIT). Each
was rebuilt from its tag with `make` and matched the binary tracked there byte for byte.

| File | For | Tag | Commit | SHA-256 |
|---|---|---|---|---|
| `roms/BIOS-1.9.bin` | the COB (Storage Card Pro) | `v1.9` | `382dd25` | `0c33cdbf62e9d8d3455825692df7ff655789ee1717500b62d595c565dacc4195` |
| `roms/BIOS-2.3.0.bin` | the ACE (ACE SD Adapter) | `v2.3.0` | `b40ccd8` | `b123322bbbe026a8ce0d914545df80173a4cda2f731860e052d6e107d20dad44` |

To take a new BIOS, copy its `BIOS.bin` here under its version and add it to the `foreach` in `CMakeLists.txt`.

## vrEmu6502

`vrEmu6502/` is Troy Schrapel's [vrEmu6502](https://github.com/visrealm/vrEmu6502), under its MIT licence
(`vrEmu6502/LICENSE`), copied unchanged from [AC6502-PICOCALC](https://github.com/AC6502/AC6502-PICOCALC)'s
`src/cpu/vrEmu6502/`. It is built as it comes, without this firmware's warning flags.
