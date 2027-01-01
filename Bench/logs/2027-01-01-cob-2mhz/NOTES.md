# 2027-01-01: the COB at 2 MHz with the Hitachi and the good can

The COB's first runs at 2 MHz (issue #5). 2 MHz is a test here, not a supported clock.

## The rules, written before any run

| Run, at 2 MHz | Clean if |
|---|---|
| `romreads` ×1 | 0 misses in 2,048 passes |
| `ramwrites` ×1 | 64 passes, 0 wrong, the code sum intact, and a progress line about every 32 s (at 1 MHz it is about 64 s) |

- **Both clean:** the COB runs clean at 2 MHz with the Hitachi. Issue #5 closes.
- **Either fails or stops, or the COB doesn't start:** the same once with the 1 MHz can, nothing else changed. Clean there
  means it fails only at 2 MHz. Then stop, and the owner decides.
- "Stopped" means serial went silent for 3 minutes. It doesn't say whether the CPU or the serial path stopped.

## What happened

At 2 MHz the COB started on BIOS 1.9, that chip's first start in it, and answered at BASIC's prompt. `HW_PRESENT` was `$70`:
the Serial Card, the GPIO Card and the Sound Card, all found.

| Run | Result |
|---|---|
| `romreads` ×1 | Clean: 0 misses in 2,048 passes |
| `ramwrites` ×1 | Clean: 64 passes, 0 wrong, the code sum intact, a line every 32 s |

Both clean, so by the rule issue #5 closes, and the 1 MHz can wasn't needed.

D1 on the Backplane Pro isn't bridged, so `VCC` is nominally about 4.6 V. It wasn't measured.
