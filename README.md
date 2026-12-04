# realteknet.device

A SANA-II driver for Realtek wired Ethernet controllers (not Wi-Fi) on AmigaOS 3.x,
using pcie.library. One driver is meant to cover the family: the 8139 and 8139C+ PCI
cards, the 810x PCI Express 100 Mbit chips, and the 8169 and 8168/8111 gigabit
controllers.

**It does not work yet.** This is the starting skeleton: it builds, finds the
controllers and reads their address, but cannot send or receive. `OpenDevice()` fails.
That much has been checked on QEMU's `rtl8139`; nothing has been tried on real hardware.

`RealtekNetInfo` lists each Realtek Ethernet controller with its PCI revision, chip
version, MAC address and link state. Its output from real machines is useful.

Build with the m68k-amigaos toolchain using `cmake -S . -B build` and
`cmake --build build`. See [sources and licensing](SOURCES.md).

## Status

| Controllers | Status |
|---|---|
| 8139, 8100 (`10ec:8139`, revision below `0x20`) | Not implemented |
| 8139C+ (`10ec:8139`, revision `0x20`; QEMU `rtl8139`) | Not implemented |
| 810x PCI Express (`10ec:8136`) | Not implemented |
| 8169, 8110 (`10ec:8169`, `8167`) | Not implemented |
| 8168, 8111, 8411 (`10ec:8168`, `8161`) | Not implemented |
| 8125, 8126 (2.5 and 5 Gbit) | Later, if wanted |

## Development

Written with the help of Claude (Anthropic), under review by the maintainer.
