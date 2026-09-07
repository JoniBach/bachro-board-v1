# bachropad v1m

First-iteration standalone firmware for the `bach-board-v1`/`ba-chropad`
macropad: 6x4 direct-GPIO key matrix (24 switches, 4 of which are also
rotary encoder push-buttons) + 4 direct-GPIO quadrature rotary encoders +
a local I2C OLED. No dock/split behavior yet -- see the parent
`bach-board-v1` README's domain model for that (planned second
iteration); this keymap only targets `STANDALONE` mode.

* Keyboard Maintainer: [james](https://github.com/jonibach)
* Hardware: KiCad source at `bach-board-v1/bach-board` (`pad.kicad_sch`,
  fabricated as the `pad-m` PCB variant). MCU is a Waveshare RP2040-Zero
  (RZ1).

## Pinout (derived from `pad.kicad_sch` net dump, cross-checked against
copper on the actual `pad-m.kicad_pcb`)

| GPIO  | Net      | Notes                          |
|-------|----------|---------------------------------|
| GP0   | ROW5     | key matrix, bottom row          |
| GP1   | ROW4     |                                  |
| GP2   | ROW3     |                                  |
| GP3   | ROW2     |                                  |
| GP4   | ROW1     |                                  |
| GP5   | ROW0     | key matrix, top row (encoder push-buttons) |
| GP6   | SW1_A    | encoder 1 (leftmost)             |
| GP7   | SW1_B    |                                  |
| GP8   | SW2_A    | encoder 2                       |
| GP9   | SW2_B    |                                  |
| GP10  | SW3_A    | encoder 3                       |
| GP11  | SW3_B    |                                  |
| GP12  | SW4_A    | encoder 4 (rightmost)            |
| GP13  | SW4_B    |                                  |
| GP14  | COL3     | key matrix, rightmost column     |
| GP15  | COL2     |                                  |
| GP26  | COL1     |                                  |
| GP27  | COL0     | key matrix, leftmost column      |
| GP28  | SDA      | shared I2C: local OLED (J1) + dock connectors (J2/J3/J4) |
| GP29  | SCL      |                                  |

Diode direction is COL2ROW (diode anode on the switch/column side, cathode
on the row side -- confirmed directly from `pad.kicad_sch`'s parsed
symbol/net data, not assumed from a template).

**This pinout was derived from the schematic + PCB copper, not hand-typed
from memory.** If `pad.kicad_sch` changes, re-derive it (see the
`kicad-qmk-pinout` skill in the parent workspace) before trusting this
table again.

## A hardware documentation gap found during bring-up

`pad.kicad_sch` was re-annotated to a clean sequential `D1-24`/`SW1-24`
numbering at some point *after* `pad-m.kicad_pcb` was fabricated. The
physical board's silkscreen (and its Gerbers/BOM in `production/`) still
carry the older `D61-84`/`SW1-4`+`SW62-82` scheme (with `SW77` unused).
Verified this is a naming-only drift, not an electrical one: net-by-net,
the copper on `pad-m.kicad_pcb` matches the current schematic's rows,
columns, and independent per-encoder GPIO pairs exactly. The keymap
comments above use the physical (silkscreen) reference numbers so they
match what you can actually read off the board; this pinout table uses
net names, which are unaffected by the renumbering either way.

## Status

- [ ] 6x4 key matrix -- not yet flashed/confirmed on hardware. Pinout
      above is derived, not hardware-verified.
- [ ] 4x direct-GPIO rotary encoders -- all four currently mapped to
      volume up/down (CW = up) as a first pass; no per-encoder behavior
      yet. `ENCODER_RESOLUTION` left at QMK's default (4) -- the sibling
      `bachro-pad-v1` board needed 2 for its EC11E parts (2 quadrature
      transitions per detent instead of the usual 4), so check this first
      if rotation feels like it's firing on every other detent or not
      registering reliably.
- [x] OLED (J1, I2C, 128x32 @ default address 0x3C) -- confirmed working
      on hardware. Shows a live debug view: title, last keycode (hex),
      matrix row/col (or encoder index on rotation), and a naturalised
      label. Panel is mounted physically reversed on the board (same
      issue `bachro-pad-v1`'s OLED had) -- `oled_init_user()` returns
      `OLED_ROTATION_180` to correct for it.
- [x] Dock/split behavior (`keymaps/split_test`) -- confirmed working on
      hardware: two boards docked over the shared 4-pin connector, one
      cabled (master), one not (peripheral), correctly auto-elect roles
      and relay matrix + encoder events across the link. See below for
      the design, the real bug that blocked it initially, and what's
      still not implemented relative to the full `bach-board-v1` README
      domain model.

## Dock/split (`keymaps/split_test`)

Bring-up test for two identical `bachropadv1m` boards docked together over
the shared 4-pin magnetic pogo connector, acting as one combined
48-key/8-encoder keyboard. Whichever board has its own USB cable becomes
master (`usb_detect`); the other is the peripheral, matching the parent
README's "own-cable-wins" mode resolution rule. Both boards run the exact
identical firmware image -- no separate left/right builds, since the
hardware is physically symmetric.

**The transport is a QMK "vendor" serial link over `GP28`, not real I2C**
(`split.serial.driver: "vendor"`, `keymap.json`). The README's plan calls
for I2C1 on the connector-facing bus, but QMK's I2C split transport only
has a working slave-mode implementation for AVR in this QMK checkout --
RP2040/ChibiOS has no slave-mode I2C wired up at all (its I2C driver
hard-disables slave mode at init), and bolting on the Pico SDK's own
interrupt-driven I2C slave library would mean it fighting ChibiOS's own
I2C0 interrupt handler over the same vector. Real I2C was ruled out as
high-risk, hard-to-debug territory. `GP29` (SCL) is unused by this
keymap; only `GP28` (the SDA line, repurposed) carries the link.

**A real bug, found and fixed during bring-up:** the first attempt used
QMK's generic cross-platform bitbang serial driver
(`platforms/chibios/drivers/serial.c`, CPU-timed via `wait_us`) instead
of `vendor`. It compiled cleanly and looked correct by inspection, but on
real hardware the master never saw the peripheral respond to its opening
handshake pulse at all (`is_transport_connected()` stayed false) --
confirmed not a wiring problem (continuity checked out solid on both GND
and the signal line) and not the dual-master bug (reproduced with forced,
hardcoded roles via temporary `is_keyboard_master()`/`is_keyboard_left()`
overrides, ruling out `usb_detect` race conditions entirely). The tell:
grepping every RP2040 split keyboard in this QMK checkout, *none* use
`"driver": "bitbang"` -- all of them use `"driver": "vendor"` (one uses
`"usart"`). `vendor` on RP2040 runs a real UART state machine on the
chip's PIO (Programmable I/O) hardware block with cycle-exact timing,
instead of bitbanging GPIO from software -- switching to it fixed the
link immediately, first try. Lesson: check what the rest of the ecosystem
actually uses for a given platform before trusting "it compiles" on a
driver that's merely platform-*compatible*, not platform-*proven*.
`bachropadv1m/halconf.h`'s `PAL_USE_CALLBACKS`/`PAL_USE_WAIT` overrides
(needed only by the old bitbang driver's edge detection) were removed
once `vendor` didn't need them.

**Why this isn't the full README domain model yet:**

- **No OLED in this keymap -- confirmed necessary, not just theoretical,
  and confirmed hard to fix, not just a config flag away.** The OLED and
  the split link share the exact same two physical wires on this hardware
  (there's no separate local I2C0 bus yet, per the README's own open
  item). Two throwaway forks tried to solve this and both are kept as
  documented failures rather than deleted, since the failure mode of each
  is useful information for whoever picks this up next:
    - `keymaps/split_test_oled` just flips `features.oled` back on with
      no other changes, to test whether the conflict bites in practice or
      was only theoretical. It does, badly: once a peripheral is present,
      the master's OLED corrupts to garbage *and* the split link stops
      relaying keys -- real I2C traffic and the PIO-based serial link
      actively fighting over `GP28` in real time. Standalone (no
      peripheral docked), OLED works fine even in this keymap, matching
      `default` -- corruption only starts once a peripheral is present
      and polling begins.
    - `keymaps/split_test_oled_fix` (+ keyboard-level `bachropadv1m.c`)
      attempted the obvious-sounding fix: since both the I2C driver and
      the PIO-based serial driver are synchronous/blocking, explicitly
      hand `GP28`'s hardware function back and forth between them
      (`gpio_set_function()`) around each use instead of leaving it
      permanently claimed by one. This made things *worse*, not better --
      even fully standalone with no peripheral present at all, the OLED
      showed glitchy/garbled text and typing became laggy or
      unresponsive. The likely reason: the master's split code polls
      continuously every single scan cycle even with nothing to talk to,
      and `oled_task_kb()` was being called unthrottled on every single
      main-loop pass too -- so the pin was being wrenched back and forth
      far more violently than "both drivers are blocking" accounted for.
      It's also plausible ChibiOS's I2C driver assumes permanent pin
      ownership from `i2cStart()` onward and gets its internal bus-state
      tracking confused when another peripheral (PIO) drives the same pin
      in between transactions, even briefly and even without literal
      overlap -- a bare function-register flip may not be enough; the I2C
      peripheral might need an explicit reset/re-prime each time it gets
      the pin back. Neither of those was tried before this attempt was
      abandoned.
    - **Net lesson:** this is a two-time miss at estimating difficulty for
      a hardware pin-sharing trick in one session (the earlier abandoned
      real-I2C-slave idea was the first). Treat any future attempt at
      this as needing actual throttling + I2C re-init investigation from
      the start, not a quick register-flip fix -- and validate
      incrementally (confirm standalone is still solid *before* ever
      testing with a peripheral docked), rather than jumping straight to
      the full docked scenario like both attempts here did.
  Until one of {careful pin-arbitration redone properly, a hardware
  revision with the OLED on separate pins} happens, `features.oled` stays
  off entirely for `split_test` (both boards) -- that's the confirmed
  safe, working state for actual use.
- **No mux, no chaining, no identity handshake, no landscape wiring.**
  This is the simplest possible case: exactly 2 identical boards, 1
  connector each, symmetric roles decided purely by which one has a USB
  cable. FR10 (mux fan-out), FR11 (chaining), FR8 (landscape), and the
  side/position identity-write handshake are all unimplemented.
- **Combined layout is a raw 12x4 array, not a `LAYOUT_` macro.**
  `matrix_size` (`keymap.json`) doubles `MATRIX_ROWS` from 6 to 12; rows
  0-5 are this board's own matrix, rows 6-11 are whatever the docked
  board reports. The far board's keys are temporarily mapped to visible
  digits/symbols (`1234567890-=`) rather than real intended keycodes,
  purely so a press is unambiguous about which physical board it came
  from during bring-up (an earlier attempt used `F13`-`F24` for the same
  purpose, but those type no visible character in a plain text field,
  which made "relay is broken" and "relay works but you can't see it"
  indistinguishable during testing). Encoders follow the same split: this
  board's 4 are indices 0-3 (volume, same as `default`), the far board's
  are 4-7 (page up/down), via `NUM_ENCODERS_LEFT`/`NUM_ENCODERS_RIGHT` in
  `keymaps/split_test/config.h` (the stock `encoder_quadrature.c` driver
  offsets the far side's indices by `NUM_ENCODERS_LEFT` automatically).
- **Untested: docking with only dock-connector power (no second USB
  cable).** All hardware confirmation so far used both boards on their
  own independent USB-C cables specifically to isolate the link from
  power delivery. A separate, real finding from that same bring-up
  session: powering the peripheral purely from the dock connector's
  borrowed 3.3V rail caused a brief power-on flash followed by a crash --
  a likely brownout (the master's regulator may not have headroom for
  two boards, or the pogo connector's contact resistance is marginal).
  That's a hardware question, unresolved, and orthogonal to the link
  itself now being confirmed good.
- **`keymaps/split_test_master`/`keymaps/split_test_peripheral`** are
  throwaway diagnostic keymaps that forced a fixed role (bypassing
  `usb_detect` via a weak-symbol override) specifically to test the link
  with both boards independently cabled, ruling out dual-master
  contention as a variable. They're no longer needed now that the
  consolidated single-image `split_test` is confirmed working, and can
  be deleted.

## Build environment

This machine's toolchain lives at `C:\QMK_MSYS` (the official QMK MSYS2
distribution), not the plain Git Bash `qmk` pip package -- the pip-installed
CLI refuses to run outside a real MSYS2 `mingw64` interpreter. Plain `make
bachropadv1m:default` also fails here because `make`'s subprocess spawning
drops the `HOME`/`SHELL` env vars that the `qmk` CLI needs; use `qmk compile`
directly instead. From a shell with these set:

    export PATH="/c/QMK_MSYS/opt/qmk/bin:/c/QMK_MSYS/mingw64/bin:/c/QMK_MSYS/usr/bin:$PATH"
    export MSYSTEM=MINGW64
    export SHELL="/c/QMK_MSYS/usr/bin/bash.exe"
    export HOME="/c/Users/jamez"
    export USERPROFILE="C:\Users\jamez"
    cd /c/Users/jamez/qmk_firmware
    qmk compile -kb bachropadv1m -km default

This keyboard directory needs to be a junction from
`qmk_firmware\keyboards\bachropadv1m` to this repo path (same approach
`bachro-pad-v1-firmware` used) -- the source of truth lives here, not in
the qmk_firmware checkout.

Note: QMK keyboard folder names may not contain hyphens (regex
`^[0-9a-z][0-9a-z_/]*$`), hence `bachropadv1m`.

Output: `.build/bachropadv1m_default.uf2` in the qmk_firmware tree -- copy
that to the RP2040-Zero while it's in BOOTSEL mode (hold BOOT, plug in
USB) to flash.

## Bootloader

Enter the bootloader in 3 ways:

* **Bootmagic reset**: Hold down the key at (0,0) in the matrix and plug in the keyboard
* **Physical reset button**: RP2040-Zero has a BOOT button -- hold it while plugging in
* **Keycode in layout**: Press the key mapped to `QK_BOOT` if it is available (not bound in the default keymap yet)
