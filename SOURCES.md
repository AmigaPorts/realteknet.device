# Sources

- `include/private/specialstats.h`: the private statistic identifiers and name strings are those
  of rondoval's [genet.device](https://github.com/rondoval/emu68-genet-driver)
  (`genet.device/include/genet/genet_specialstats.h`, revision `305d38c`, MPL-2.0 OR GPL-2.0+,
  used under MPL-2.0). No genet.device code was copied.
- The SANA-II layer, unit task, reboot hook, pcie.library glue and `tests/sanastress.c` come
  from [intelgigabit.device](https://github.com/AmigaPorts/intelgigabit.device) (MPL-2.0,
  revision `972e1b3`), which builds on virtionet.device, i219.device and bcm5720.device, all MPL-2.0.
- `src/devices.c` is written by hand; identifiers were checked against the pci.ids database.
- `src/transport.c`, `src/rtl8139.c` and `src/rings.c` are written for this driver. Register
  offsets, bits and chip behaviour are hardware facts, checked against QEMU 10.0.0's
  `hw/net/rtl8139.c` (MIT-style licence) and, for the registers and descriptor bits that differ on
  the later chips, FreeBSD's `sys/dev/rl/if_rlreg.h`. No code was copied from either. Some values
  have not been checked against a datasheet or hardware, including the shifted receive error bits
  of the gigabit chips.

- `src/counters.c`: the missed-frame register, the counter dump command and layout, and the
  transmit status retry and underrun bits are likewise hardware facts, checked against the same
  QEMU file and `if_rlreg.h`; no code was copied. Only the dump command and layout have been seen
  to work, under QEMU. Nothing here is checked against a datasheet or on an 8169 or 8168.

## References for the transport

| Reference | Licence | Use |
|---|---|---|
| Realtek datasheets (8139C+ and others) | documentation | primary source |
| QEMU `hw/net/rtl8139.c` | MIT-style | what the emulated card really does |
| OpenBSD `sys/dev/pci/if_rge.c`, `if_rgereg.h` (8125, 8126) | ISC | may be reused with its notice kept |
| FreeBSD `sys/dev/rl`, `sys/dev/re`; OpenBSD `sys/dev/ic/re.c`, `rtl81x9.c` | BSD-4-Clause | read to understand chip behaviour only: **do not copy**, the advertising clause would follow the code |
| Linux `8139too`, `8139cp`, `r8169` | GPL | **do not copy or adapt** |

OpenBSD's rge driver loads firmware images distributed separately. Their licence has not been
checked; do so before shipping or depending on them.
