# realteknet.device: handoff plan

Skeleton created 2026-12-04 from intelgigabit.device `972e1b3`. The repository is
AmigaPorts/realteknet.device. It builds. Under QEMU's `rtl8139`, `RealtekNetInfo` reports `10ec:8139 rev 20`, chip
version `74800000`, the MAC address and a 100 Mbit link, and `OpenDevice()` fails cleanly.

## Goal

One SANA-II driver for Realtek's wired PCI and PCI Express controllers. Do as much as possible
in QEMU first, then test the other chips on real hardware. Wi-Fi and USB chips are out of scope.

## Rules

- MPL-2.0. No GPL code. See the reference table in `SOURCES.md`: Realtek's BSD drivers carry the
  4-clause licence, so write our own code.
- All PCI access through pcie.library. No emulator changes.
- ROM-able module: `ldscript.lds` forbids `.data` and `.bss`, so every table must be `static const`.
- Commit or push only when the maintainer asks. Public attribution uses the GitHub noreply address
  set in this repo's git config.
- Report only what was actually run. A chip revision is not supported until someone has tried it.
- Formatting follows `.clang-format` (AmigaPorts shared C style).

## What exists

- Done: PCI identification (`src/devices.c`, family depends on PCI revision for `10ec:8139`),
  first memory BAR mapping, station address and chip version, link state, `RealtekNetInfo`.
- Taken over unchanged apart from names: SANA-II layer, unit task, `ColdReboot()` hook, `SanaStress`.
- Stubbed: all of `src/transport.c`. `rtlQuiesce()` returns FALSE, so open fails and bus mastering
  stays off. The interface is `include/private/transport.h`; its sizes assume 16-byte descriptors.

Known weakness: on the 8139 family the duplex mode is read from the basic mode control register,
which need not reflect what auto-negotiation chose (QEMU shows "half"). Derive it from the
advertisement and link partner registers.

## Order of work

1. **8139 old mode.** One physically contiguous receive buffer written as a ring, four transmit
   slots. Check against the datasheet: ring sizes and wrap behaviour, the read-pointer offset,
   alignment, early transmit threshold.
2. **8139C+ mode.** Receive and transmit descriptor rings. This is also the base for gigabit.
3. **8169 and 8168/8111** on real hardware. Per-revision table keyed on `chip_version`; many
   revisions need their own setup. Start without firmware or PHY patches and record what fails.
4. **810x** (shares most of step 3).
5. **8125/8126**, only if wanted: OpenBSD's rge driver is a reusable ISC reference.

Suggested layout: `src/transport.c` for the shared interface and dispatch, with one file for the
8139 mode and one for the descriptor rings. Keep `transport.h` as the only thing `unit.c` and
`sana.c` see.

For each step: `rtlQuiesce()` must stop anything firmware left running before bus mastering, and
`rtlHalt()` must be safe with interrupts disabled (register accesses only).

## Testing in QEMU

- `-device rtl8139,netdev=n0 -netdev user,id=n0`. In QEMU 10 it identifies as an **8139C+**
  (PCI revision `0x20`, chip version `0x74800000`) and implements both C+ descriptor mode and the
  old mode.
- Testing step 1 therefore needs a test-only way to force the old path (a build option, not a user
  setting), and it still is not a real 8139.
- QEMU has no 8169 or 8168.
- Use a copy of the Workbench disk, never the original, and keep copies under `/home`, not `/tmp`.
  Boot with `-vga std`. Never write to `SER:`.
- `SanaStress <device> <count>`, `reboot` and `unload` modes: see `tests/sanastress.c`. sana2loop's
  SanaInfo, SanaConform, SanaSend and SanaDump are also useful.
- Roadshow: put the driver in `DEVS:Networks/`, the file from `NetInterfaces/` in
  `DEVS:NetInterfaces/`, then ping, transfer a large file both ways from a server on the host
  (`10.0.2.2` in the guest), compare SHA-256 sums, `NetShutdown`, `AddNetInterface` and repeat.
- Setup quirks: `Run >file command` halves guest speed (use `Run >NIL:`), `Avail FLUSH` never
  returns, and a guest reboot ends at the insert-disk screen.

## Lessons from intelgigabit.device

- Deliver received frames with the read still queued while filter and copy hooks run; do not
  rotate or reinsert requests.
- Stop units using `SIGF_SINGLE`; do not depend on `AllocSignal()` at last close.
- Check what the emulated chip really does before trusting documentation: QEMU's igb needed a
  descriptor format and a PHY restart that the plan had not expected.

## Not decided

- Clone cards with other PCI vendor IDs that use the same chips.
- Whether any gigabit revision will require firmware.
