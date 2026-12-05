# realteknet.device

A SANA-II driver for Realtek wired Ethernet controllers (not Wi-Fi) on AmigaOS 3.x,
using pcie.library. One driver is meant to cover the family: the 8139 and 8139C+ PCI
cards, the 810x PCI Express 100 Mbit chips, and the 8169 and 8168/8111 gigabit
controllers.

**Early, and only tested under emulation.** The 8139C+ works on QEMU's `rtl8139`, as does
the original 8139's mode on that same emulated chip (using a test build option). Nothing has
been tried on real hardware, and QEMU emulates none of the other chips.

`RealtekNetInfo` lists each Realtek Ethernet controller with its PCI revision, chip
version, MAC address and link state (for chips the normal build does not drive, only the
experimental version shows those details: see below). Its output from real machines is useful.

Build with the m68k-amigaos toolchain using `cmake -S . -B build` and
`cmake --build build`. See [sources and licensing](SOURCES.md).

## Status

| Controllers | Status |
|---|---|
| 8139, 8100 (`10ec:8139`, revision below `0x20`), 8139 CardBus (`10ec:8138`) | Written; run only on QEMU's 8139C+ forced into this mode |
| 8139C+ (`10ec:8139`, revision `0x20`; QEMU `rtl8139`) | Passes the tests below under QEMU |
| 810x PCI Express (`10ec:8136`) | Written, never run; off by default |
| 8169, 8110 (`10ec:8169`, `8167`) | Written, never run; off by default |
| 8168, 8111, 8411 (`10ec:8168`, `8161`) | Written, never run; off by default |
| 8125, 8126 (2.5 and 5 Gbit) | Later, if wanted |

Tested under QEMU 10 in both modes: sana2loop's SanaInfo, SanaConform and an ARP exchange;
600 pings with offline/online cycles, before and after unloading the driver; stopping the
controller when the machine reboots; and with Roadshow 1.15, DHCP, ping, a 32 MB download and
upload with matching SHA-256, then a network shutdown, restart and second download. A temporary
test build also sent raw frames of 1514 to 1518 bytes (1519 is refused) and forced occasional
transmit failures: each was reported to the sender and traffic carried on.

## Untested chips

The normal build drives only the 8139 and 8139C+ families (which have themselves only run
under emulation). It gives no unit to any other Realtek chip and does not touch its
registers; `RealtekNetInfo` names it and says so.

Testers with an 810x, 8169 or 8168 can build with `-DRTL_ENABLE_UNTESTED=ON`, or take the
`realteknet.device-experimental.lha` artifact from the Build workflow.

- For the chip version, MAC address and link state, run the experimental `RealtekNetInfo` on
  its own. It needs no driver installed and does not start the controller, though it does
  mask the chip's interrupts.
- Expect the driver to fail: this code has never run, and a fault in it could hang the
  machine or corrupt memory. Use a system you can afford to lose.
- Before installing the experimental driver, take any `RealtekNet` file out of
  `DEVS:NetInterfaces`, so that nothing opens it at boot. Bring it up by hand with
  `AddNetInterface` first.
- Units for the 8139 families are numbered first, so those cards keep their numbers; the
  other chips follow. The experimental version says so in its ID string.

## Statistics

`S2_GETGLOBALSTATS` includes in `Overruns` the frames the controller had no room for, and in
`BadData` the bad frames it counted itself, where it reports them. `S2_GETSPECIALSTATS` returns
the records below, counted since the unit last came online. A record the controller cannot
supply is left out rather than reported as zero. Show each record's name string: the low
sixteen bits alone are not unique across drivers.

The first three are the standard Ethernet statistics. The others use the identifiers and names
of [genet.device](https://github.com/rondoval/emu68-genet-driver), where the meaning matches.
All identifiers are in `include/private/specialstats.h`; add `0x00010000` to the numbers below.

| ID | Name | Supplied by |
|---|---|---|
| `0x0000` | Bad multicasts: multicast frames in nobody's list, while no opener is promiscuous | all |
| `0x0001` | Retries | 8139 |
| `0x0002` | FIFO underruns | all |
| `0x1000` | `rx_overruns` | all |
| `0x1004`, `0x1006`-`0x1008` | `rx_length_errors`, `rx_other_errors`, `rx_orphan`, `rx_buffer_errors` | all |
| `0x1005` | `rx_fragmented` | 8139C+ and later |
| `0x1010`, `0x1014` | `tx_dropped`, `irq0_count` (all interrupts) | all |
| `0x1106`, `0x1147`, `0x1148` | `hw_rx_align_err`, `hw_tx_single_col`, `hw_tx_multi_col` | 8139C+ and later |

On the 8139C+ and later, FIFO underruns, `rx_overruns` and the last row come from the chip's
counter dump, and are left out if it never completes. The dump's missed-frame, alignment and
underrun counts are 16 bits wide and sampled once a second, so a faster rate is under-counted. Under QEMU the dump completes; none of the
error counts has been seen to rise there or on hardware.

## Installing with Roadshow

Copy `realteknet.device` to `DEVS:Networks/` and `NetInterfaces/RealtekNet` to
`DEVS:NetInterfaces/`.

## Development

Written with the help of Claude (Anthropic), under review by the maintainer.
