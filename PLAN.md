# realteknet.device: handoff plan

Skeleton created 2026-12-04 from intelgigabit.device `972e1b3`; transport written the same
day. The repository is AmigaPorts/realteknet.device. The 8139C+ mode, and the original 8139
mode forced on the same emulated chip, pass under QEMU's `rtl8139`. Nothing has run on real hardware.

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

- PCI identification (`src/devices.c`, family depends on PCI revision for `10ec:8139`),
  `RealtekNetInfo`, and the SANA-II layer, unit task, reboot hook and `SanaStress` taken from
  intelgigabit.device.
- `src/transport.c`: reset, interrupts, station address, link; dispatches to
  `src/rtl8139.c` (original mode) or `src/rings.c` (descriptor rings). `unit.c` and `sana.c`
  see only `include/private/transport.h`.
- `rtlFamilyEnabled()` (`src/devices.c`) binds only the families in `rtlFamilyTested()`, the
  8139 and 8139C+, unless built with `-DRTL_ENABLE_UNTESTED=ON`. CI also builds that version
  for testers. Those two are enabled on emulator testing alone; add any other family only
  after it has run on real hardware.
- `-DRTL_TEST_FORCE_8139=ON` drives an 8139C+ in the original mode, for emulator testing only.

## Remaining work

1. **Original 8139 on a real card.** Check against the datasheet and hardware: the
   "still copying" header value, receive overflow recovery, and recovery from an aborted frame
   (the controller is restarted; QEMU never aborts, so only a forced failure has exercised it).
2. **8139C+ on a real card.**
3. **8169 and 8168/8111** on real hardware. `rings.c` handles the moved transmit poll register,
   14-bit receive length and shifted error bits, but none of that has run. Expect to need a
   per-revision table keyed on `chip_version`; many revisions need their own setup, and PHY
   power-up may be required. Start without firmware or PHY patches and record what fails.
4. **810x** (shares most of step 3).
5. **8125/8126**, only if wanted: OpenBSD's rge driver is a reusable ISC reference.

For each chip: `rtlQuiesce()` must stop anything firmware left running before bus mastering, and
`rtlHalt()` must be safe with interrupts disabled (register accesses only).

## Testing in QEMU

- `-device rtl8139,netdev=n0 -netdev user,id=n0`. In QEMU 10 it identifies as an **8139C+**
  (PCI revision `0x20`, chip version `0x74800000`) and implements both C+ descriptor mode and the
  old mode.
- Test the original mode by building a second copy with `-DRTL_TEST_FORCE_8139=ON`. It still is
  not a real 8139.
- QEMU has no 8169 or 8168.
- Use a copy of the Workbench disk, never the original, and keep copies under `/home`, not `/tmp`.
  Boot with `-vga std`. Never write to `SER:`.
- `SanaStress <device> <count>`, `reboot` and `unload` modes: see `tests/sanastress.c`. sana2loop's
  SanaInfo, SanaConform, SanaSend and SanaDump are also useful.
- Roadshow: put the driver in `DEVS:Networks/`, the file from `NetInterfaces/` in
  `DEVS:NetInterfaces/`, then ping, transfer a large file both ways from a server on the host
  (`10.0.2.2` in the guest), compare SHA-256 sums, `NetShutdown`, `AddNetInterface` and repeat.
- The x86ume image built from `58b8d2f` sometimes page-faults early in boot (`CR2=0xffffffdd`),
  also with no network card at all. Check `serial.log` for `Exception` before blaming the driver.
- Setup quirks: some commands leave x86ume's `graphics.library display` task permanently ready,
  so each network round trip gains about 80 ms (one time slice). Seen after `Run >file command`
  (use `Run >NIL:`) and after sana2loop's SanaSend rejected an oversized capture; the task was
  confirmed ready in the second case only. `Avail FLUSH` never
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
