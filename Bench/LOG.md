# Bench log

Every bench session on the COB, newest first, one entry per session. Each entry gives the machine and its boards,
the parts that matter with their date codes or lots, the jumpers and switches, the clock, the ROM, the program, the
result, the session's log folder, and a one-line conclusion. A session on another machine that used a board from this
repository has a one-line pointer under *Sessions on other machines*. How the folders are laid out is in
[README.md](README.md).

---

## 2027-01-01 · The COB at 2 MHz with the Hitachi and the good can
<!-- bench session: logs/2027-01-01-cob-2mhz/ -->

- **Machine:** COB: the Backplane Pro Rev 1.0, all five slots filled; the CPU Card Rev 1.0; the Memory Card Rev 1.0, the RAM and the BIOS; the Serial Card Rev 1.0; the GPIO Card Rev 1.0, nothing on its ports; the Sound Card Rev 1.0, with an ARMSID
- **Parts:** The Memory Card's RAM: a Hitachi HM62256LP-70
- **Supply:** USB-C through the Backplane Pro's own diode, D1, which is not bridged (owner): nominally about 4.6 V at VCC, not measured
- **Jumpers and switches:** the I/O windows at the BIOS's: the Serial Card IO 5, the GPIO Card IO 6, the Sound Card IO 7; CTS EN on ground (owner)
- **Clock:** 2 MHz, the unmarked (good) can, MCO-1510A TQG 9H, in the Backplane Pro's socket
- **ROM:** BIOS 1.9 (SHA-256 0c33cdbf…)
- **Program:** `romreads`, `ramwrites`
- **Result**, run by run in order:
  - `romreads` ×1: 0 failures (2mhz-run1)
  - `ramwrites` ×1: 0 failures (2mhz-run1)
- **Log:** [`logs/2027-01-01-cob-2mhz/`](logs/2027-01-01-cob-2mhz/), with the rules written before the runs in `NOTES.md`
- **Conclusion:** the COB runs clean at 2 MHz with the Hitachi, its bus full, and its supply low: USB-C through D1, nominally about 4.6 V, where the CPU, the serial chip and the can are rated from 4.75 V. 1 MHz stays its clock. Closes issue #5.

## 2026-12-29 · The EEPROM to BIOS 1.9 before its release

- **Machine:** no machine: the Memory Card's AT28C256, in the TL866II+.
- **Program:** `minipro`: read twice first, then written, verified, and read back twice.
- **Result:** BIOS 1.8 (SHA-256 `0343d53e…`) → BIOS 1.9 before its release, SHA-256 `0c33cdbf…`, every
  read-back matching. It is the image the KIM Board passed the suite with the same day.
- **Log:** none; the reads are binary and stay on the bench machine.
- **Conclusion:** the chip is ready for the COB. It hasn't been started in it yet.

## 2026-11-23 · The EEPROM to BIOS 1.8, and the Keyboard Encoder Helper's firmware

- **Machine:** no machine: the Memory Card's AT28C256 and the Keyboard Encoder Helper's ATmega1284, each out of its
  socket, in the TL866II+.
- **Program:** `minipro`: each written and verified; the EEPROM read back to its image twice, the ATmega three times.
- **Result:** the EEPROM BIOS 1.6 → 1.8, SHA-256 `0343d53e…`. The ATmega (chip ID `1E9706`, fuses `ff/ff/ff`) from an
  older build (read as `813ba0b4…`) to the keyboard controller's firmware with the joystick-port fixes (hex
  `383f6179…`, flash image `e17ecace…`). Every read-back matched.
- **Log:** none; the reads are binary and stay on the bench machine.
- **Conclusion:** the COB runs BIOS 1.8. The new firmware hasn't been tried on a COB yet: typing, a key with a stick
  held, and the PS/2 keyboard.

## 2026-11-23 · The read fault as built, at 1 MHz, and the supply

- **Machine:** the COB on the Backplane Pro, with the CPU Card, the Memory Card, the Serial Card, the Storage Card with
  the ACE's Promaster CF card, the RAM Card, the Video Card (a TMS9918A), and the 1 MB Flash Cart in a slot with
  `CartReads-1M.crt`.
- **Boards:** the Backplane Pro Rev 1.0, the CPU Card Rev 1.0, the Memory Card Rev 1.0, the Serial Card Rev 1.0, the
  Storage Card Rev 1.0, the RAM Card Rev 1.0, the Video Card Rev 1.0, the Clock Card Rev 1.0; and the Flash Cart Rev
  1.0, 1 MB build (6502-VCS).
- **Parts:** an Alliance AS6C62256 on the Memory Card, its `RB`/`WB` gate a surface-mounted 74HC00, lots not known.
  The Backplane Pro's 1 MHz oscillator only (the Clock Card's removed).
- **Supply:** USB through the Backplane Pro 1.0's reverse-protection diode, about 4.6 V; or the ACE's brick on the
  Clock Card's barrel jack, through the Clock Card's own diode (about 4.6 V) or with a jumper across it (about 5 V).
  VCC wasn't measured; the voltages are nominal.
- **Clock:** 1 MHz.
- **ROM:** BIOS 1.x, with the cart's loader (it shares BIOS 2.x's entry points).
- **Program:** `soak.mjs --jobs step4d` (the `VIAON` build), three runs of 16 passes a setup.
- **Result:**

  | UTC | Supply | `step4d` |
  |---|---|---|
  | 06:06 | USB through the Backplane Pro's diode, about 4.6 V | 0, 0, 0 |
  | 06:37 | the brick through the Clock Card's diode, about 4.6 V | 0, 2, 0 |
  | 06:45 | the brick, the Clock Card's diode jumpered, about 5 V | **21, 25, 22** |
  | 06:50 | USB through the Backplane Pro's diode again | 0, 0, 0 |

  Every failure was the pointer byte `$D7` read from RAM at `$9B` with D5 set, the ACE's own signature. A start at
  06:30 is void: the COB lost power mid-transfer.
- **Log:** [`logs/2026-11-23-as-built/`](logs/2026-11-23-as-built/), one folder a setup
- **Conclusion:** the COB has the ACE's read fault, as built, at 1 MHz, and the supply decides whether it shows. Since
  2026-11-28 the parts lists order the Hitachi HM62256LP-70 for the Memory Card's RAM; what is known about the fault is
  in 6502-ACE's [`Bench/ALLIANCE-RAM.md`](https://github.com/AC6502/AC6502-ACE/blob/main/Bench/ALLIANCE-RAM.md).

## Sessions on other machines

Sessions logged in another machine's repository that used a board from this one, newest first.

- **2027-01-01 · Backplane Helper Rev 1.0, Serial Card Rev 1.0:** used on the KIM for "The four-board KIM at 2 MHz with the Alliance and the good can". See AC6502-KIM [`Bench/LOG.md`](https://github.com/AC6502/AC6502-KIM/blob/main/Bench/LOG.md#2027-01-01--the-four-board-kim-at-2-mhz-with-the-alliance-and-the-good-can). <!-- pointer: AC6502-KIM logs/2027-01-01-fourboard-alliance-2mhz/ -->
- **2027-01-01 · Backplane Helper Rev 1.0, Serial Card Rev 1.0:** used on the KIM for "The four-board KIM at 2 MHz with the good can". See AC6502-KIM [`Bench/LOG.md`](https://github.com/AC6502/AC6502-KIM/blob/main/Bench/LOG.md#2027-01-01--the-four-board-kim-at-2-mhz-with-the-good-can). <!-- pointer: AC6502-KIM logs/2027-01-01-fourboard-good-can/ -->
- **2027-01-01 · Backplane Rev 1.0, GPIO Card Rev 1.0:** used on the DEV for "DB Controller 1.0.2 before its release: the 65C22's extra counts on the Backplane, and DEV #4". See AC6502-DEV [`Bench/LOG.md`](https://github.com/AC6502/AC6502-DEV/blob/main/Bench/LOG.md#2027-01-01--db-controller-102-before-its-release-the-65c22s-extra-counts-on-the-backplane-and-dev-4). <!-- pointer: AC6502-DEV logs/2027-01-01-dbc-idle/ -->
- **2026-12-29 · GPIO Card Rev 1.0, GPIO Helper Rev 1.0:** used on the KIM for "BIOS 1.9 before its release, on the KIM Board, and the false keys from JOY()". See AC6502-KIM [`Bench/LOG.md`](https://github.com/AC6502/AC6502-KIM/blob/main/Bench/LOG.md#2026-12-29--bios-19-before-its-release-on-the-kim-board-and-the-false-keys-from-joy). <!-- pointer: AC6502-KIM logs/2026-12-29-bios-1.9/ -->
- **2026-12-29 · RTC Adapter Rev 1.1:** used on the ACE for "BASIC's line 10 at 2 MHz: a program made of power-on RAM, and the line entered 500 times". See AC6502-ACE [`Bench/LOG.md`](https://github.com/AC6502/AC6502-ACE/blob/main/Bench/LOG.md#2026-12-29--basics-line-10-at-2-mhz-a-program-made-of-power-on-ram-and-the-line-entered-500-times). <!-- pointer: AC6502-ACE logs/2026-12-29-line-10/ -->
- **2026-12-27 · Serial Card Rev 1.0:** used on the VCS for "The first VCS Board at 2 MHz, with a second 2 MHz can". See AC6502-VCS [`Bench/LOG.md`](https://github.com/AC6502/AC6502-VCS/blob/main/Bench/LOG.md#2026-12-27--the-first-vcs-board-at-2-mhz-with-a-second-2-mhz-can). <!-- pointer: AC6502-VCS logs/2026-12-27-vcsboard-second-can/ -->
- **2026-12-27 · Serial Card Rev 1.0:** used on the VCS for "The first VCS Board at 2 MHz, with the ARMSID and the 65C22 in and out". See AC6502-VCS [`Bench/LOG.md`](https://github.com/AC6502/AC6502-VCS/blob/main/Bench/LOG.md#2026-12-27--the-first-vcs-board-at-2-mhz-with-the-armsid-and-the-65c22-in-and-out). <!-- pointer: AC6502-VCS logs/2026-12-27-vcsboard-chips-out/ -->
- **2026-12-27 · Serial Card Rev 1.0:** used on the VCS for "The first VCS Board at 2 MHz, with the ACE's RAM". See AC6502-VCS [`Bench/LOG.md`](https://github.com/AC6502/AC6502-VCS/blob/main/Bench/LOG.md#2026-12-27--the-first-vcs-board-at-2-mhz-with-the-aces-ram). <!-- pointer: AC6502-VCS logs/2026-12-27-vcsboard-ram-swap/ -->
- **2026-12-27 · Serial Card Rev 1.0, GPIO Helper Rev 1.0:** used on the VCS for "The first VCS Board, at 1 MHz and 2 MHz". See AC6502-VCS [`Bench/LOG.md`](https://github.com/AC6502/AC6502-VCS/blob/main/Bench/LOG.md#2026-12-27--the-first-vcs-board-at-1-mhz-and-2-mhz). <!-- pointer: AC6502-VCS logs/2026-12-27-vcsboard/ -->
- **2026-12-23 · RTC Adapter Rev 1.1:** used on the ACE for "The RTC Adapter 1.1 in the ACE, in place of the DS1511Y". See AC6502-ACE [`Bench/LOG.md`](https://github.com/AC6502/AC6502-ACE/blob/main/Bench/LOG.md#2026-12-23--the-rtc-adapter-11-in-the-ace-in-place-of-the-ds1511y). <!-- pointer: AC6502-ACE logs/2026-12-23-rtc-adapter/ -->
- **2026-12-16 · Serial Card Rev 1.0:** used on the VCS for "The three-board VCS at 1 MHz and 2 MHz, the Alliance and the Hitachi". See AC6502-VCS [`Bench/LOG.md`](https://github.com/AC6502/AC6502-VCS/blob/main/Bench/LOG.md#2026-12-16--the-three-board-vcs-at-1-mhz-and-2-mhz-the-alliance-and-the-hitachi). <!-- pointer: AC6502-VCS logs/2026-12-16-threeboard/ -->
- **2026-12-15 · Backplane Helper Rev 1.0, Serial Card Rev 1.0:** used on the KIM for "Today's KIM on BIOS 1.8, and at 2 MHz with the Hitachi". See AC6502-KIM [`Bench/LOG.md`](https://github.com/AC6502/AC6502-KIM/blob/main/Bench/LOG.md#2026-12-15--todays-kim-on-bios-18-and-at-2-mhz-with-the-hitachi). <!-- pointer: AC6502-KIM logs/2026-12-15-fourboard/ -->
- **2026-12-14 · Backplane Rev 1.0:** used on the DEV for "DB Controller 1.0.1: the keyboard, and bytes taken late at slow clocks". See AC6502-DEV [`Bench/LOG.md`](https://github.com/AC6502/AC6502-DEV/blob/main/Bench/LOG.md#2026-12-14--db-controller-101-the-keyboard-and-bytes-taken-late-at-slow-clocks). <!-- pointer: AC6502-DEV logs/2026-12-14-dbc-keyboard/ -->
- **2026-12-09 · Backplane Rev 1.0, GPIO Card Rev 1.0:** used on the ACE for "The GPIO Card on the ACE's slot and on the Backplane: the timer counts right". See 6502-ACE [`Bench/LOG.md`](https://github.com/AC6502/AC6502-ACE/blob/main/Bench/LOG.md#2026-12-09--the-gpio-card-on-the-aces-slot-and-on-the-backplane-the-timer-counts-right). <!-- pointer: 6502-ACE logs/2026-12-09-gpio-card/ -->
- **2026-12-08 · Backplane Rev 1.0:** used on the DEV for "DB Controller sitting 2: Ethernet, and the page". See 6502-DEV [`Bench/LOG.md`](https://github.com/AC6502/AC6502-DEV/blob/main/Bench/LOG.md#2026-12-08--db-controller-sitting-2-ethernet-and-the-page). <!-- pointer: 6502-DEV logs/2026-12-08-dbc-sitting2/ -->
- **2026-12-08 · Backplane Rev 1.0, GPIO Card Rev 1.0, Memory Card Rev 1.0:** used on the DEV for "DB Controller sitting 1, taken up again: the Teensy, then the bus with real cards". See 6502-DEV [`Bench/LOG.md`](https://github.com/AC6502/AC6502-DEV/blob/main/Bench/LOG.md#2026-12-08--db-controller-sitting-1-taken-up-again-the-teensy-then-the-bus-with-real-cards). <!-- pointer: 6502-DEV logs/2026-12-08-dbc-sitting1/ -->
- **2026-12-08 · Backplane Rev 1.0:** used on the DEV for "DB Controller and DB Emulator: PSRAM found however a Teensy 4.1 is sold with it". See 6502-DEV [`Bench/LOG.md`](https://github.com/AC6502/AC6502-DEV/blob/main/Bench/LOG.md#2026-12-08--db-controller-and-db-emulator-psram-found-however-a-teensy-41-is-sold-with-it). <!-- pointer: 6502-DEV logs/2026-12-08-dbc-psram-configs/ -->
- **2026-12-08 · Backplane Rev 1.0:** used on the DEV for "DB Controller: the PSRAM fix on the DEV's own Teensy, the guarded release (Q12)". See 6502-DEV [`Bench/LOG.md`](https://github.com/AC6502/AC6502-DEV/blob/main/Bench/LOG.md#2026-12-08--db-controller-the-psram-fix-on-the-devs-own-teensy-the-guarded-release-q12). <!-- pointer: 6502-DEV logs/2026-12-08-dbc-psram-fix/ -->
- **2026-12-07 · Backplane Rev 1.0:** used on the DEV for "DB Controller: the stall is the PSRAM remap's gap, not the chip (Q12)". See 6502-DEV [`Bench/LOG.md`](https://github.com/AC6502/AC6502-DEV/blob/main/Bench/LOG.md#2026-12-07--db-controller-the-stall-is-the-psram-remaps-gap-not-the-chip-q12). <!-- pointer: 6502-DEV logs/2026-12-07-dbc-psram-code/ -->
- **2026-12-07 · Backplane Rev 1.0:** used on the DEV for "DB Controller: the loose Teensy in the DEV Board (Q12)". See 6502-DEV [`Bench/LOG.md`](https://github.com/AC6502/AC6502-DEV/blob/main/Bench/LOG.md#2026-12-07--db-controller-the-loose-teensy-in-the-dev-board-q12). <!-- pointer: 6502-DEV logs/2026-12-07-dbc-teensy-swap/ -->
- **2026-12-07 · Backplane Rev 1.0:** used on the DEV for "DB Controller: the hang fixed, and the stall traced to the PSRAM chip (Q12)". See 6502-DEV [`Bench/LOG.md`](https://github.com/AC6502/AC6502-DEV/blob/main/Bench/LOG.md#2026-12-07--db-controller-the-hang-fixed-and-the-stall-traced-to-the-psram-chip-q12). <!-- pointer: 6502-DEV logs/2026-12-07-dbc-stall-psram/ -->
- **2026-12-07 · Backplane Rev 1.0, GPIO Card Rev 1.0, Memory Card Rev 1.0:** used on the DEV for "DB Controller sitting 1: the Teensy, then the bus with real cards". See 6502-DEV [`Bench/LOG.md`](https://github.com/AC6502/AC6502-DEV/blob/main/Bench/LOG.md#2026-12-07--db-controller-sitting-1-the-teensy-then-the-bus-with-real-cards). <!-- pointer: 6502-DEV logs/2026-12-07-dbc-sitting1/ -->
- **2026-11-19 · RTC Adapter (the part check for its design):** the DS1511Y from the ACE's U18 has no pin at 2, 3,
  21 or 25, so the adapter ties 21 and 25 to ground and always fits its crystal. See 6502-ACE
  [`Bench/LOG.md`](https://github.com/AC6502/AC6502-ACE/blob/main/Bench/LOG.md#2026-11-19--the-ds1511ys-pins-2-3-21-and-25).
- **2026-11-15 · Clock Card Rev 1.0:** in today's KIM, on its clock and power: it worked, and was recorded as Tested.
  See 6502-KIM [`Bench/LOG.md`](https://github.com/AC6502/AC6502-KIM/blob/main/Bench/LOG.md#2026-11-15--the-clock-card-rev-10).
- **2026-11-11 · Serial Card Rev 1.0:** in the ACE at IO5, with an R65C51P2 and JP2 and JP3 closed: clean. See
  6502-ACE [`Bench/LOG.md`](https://github.com/AC6502/AC6502-ACE/blob/main/Bench/LOG.md#2026-11-11--the-flash-carts-at-1-mhz-with-the-74hct00-the-other-writes-and-an-r65c51p2).
- **2026-11-11 · Backplane Helper Rev 1.0, Serial Card Rev 1.0, Sound Card Rev 1.0, Storage Card Rev 1.0:** in today's
  KIM for BIOS 1.7's probes. See 6502-KIM [`Bench/LOG.md`](https://github.com/AC6502/AC6502-KIM/blob/main/Bench/LOG.md#2026-11-11--bios-17-and-the-kc-monitor-v11).
- **2026-11-10 · Backplane Helper Rev 1.0, Serial Card Rev 1.0:** in today's KIM at 2 MHz. See 6502-KIM
  [`Bench/LOG.md`](https://github.com/AC6502/AC6502-KIM/blob/main/Bench/LOG.md#2026-11-10--the-read-fault-at-2-mhz).
- **2026-11-10 · Backplane Helper Rev 1.0, Serial Card Rev 1.0:** in today's KIM with the 1 MB Flash Cart. See
  6502-KIM [`Bench/LOG.md`](https://github.com/AC6502/AC6502-KIM/blob/main/Bench/LOG.md#2026-11-10--the-1-mb-flash-cart-in-the-kim).
- **2026-11-03 · Backplane Helper Rev 1.0, Serial Card Rev 1.0, Sound Card Rev 1.0:** in today's KIM for its baseline.
  See 6502-KIM [`Bench/LOG.md`](https://github.com/AC6502/AC6502-KIM/blob/main/Bench/LOG.md#2026-11-03--a-baseline-against-kimulator-130).
