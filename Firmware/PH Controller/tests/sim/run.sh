#!/bin/sh
# Builds simavr's ATmega328P and the test, and runs the firmware on it.
#   sh run.sh [path to a simavr checkout]    (default: ./simavr, fetched if it isn't there)
set -e
here=$(cd "$(dirname "$0")" && pwd)
src=${1:-$here/simavr}
commit=56ceb63
[ -d "$src" ] || { git clone -q https://github.com/buserror/simavr.git "$src" && git -C "$src" checkout -q "$commit"; }
hex=$here/../../.pio/build/atmega328p/firmware.hex
[ -f "$hex" ] || { echo "Build the firmware first: pio run"; exit 1; }
avr=${AVR_INCLUDE:-$HOME/.platformio/packages/toolchain-atmelavr/avr/include}
out=$here/build
mkdir -p "$out"
# simavr's own Makefile wants libelf, which only its ELF loader uses, and every AVR. This is one AVR and a .hex.
printf '#define CONFIG_MEGA328 1\n' > "$out/sim_core_config.h"
printf '#include "sim_core_config.h"\nextern avr_kind_t mega328;\nextern avr_kind_t * avr_kind[];\n#ifdef AVR_KIND_DECL\navr_kind_t * avr_kind[] = { &mega328, NULL };\n#endif\n' > "$out/sim_core_decl.h"
printf 'int elf_read_firmware(const char *f, void *w) { return -1; }\nvoid sim_default_mcu(void *w, const char *f) {}\n' > "$out/no_elf.c"
sim=$src/simavr
files=$(ls "$sim"/sim/*.c | grep -v -e sim_elf -e run_avr)
# shellcheck disable=SC2086
cc -O2 -w -std=gnu99 -DCONFIG_SIMAVR_VERSION='"test"' -I"$out" -I"$sim/sim" -I"$sim/cores" -I"$sim/cores/avr" -idirafter "$avr" \
  -o "$out/test_paddles" "$here/test_paddles.c" $files "$sim/cores/sim_mega328.c" "$sim/cores/sim_megax8.c" "$out/no_elf.c" -lm
"$out/test_paddles" "$hex"
