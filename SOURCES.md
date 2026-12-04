# Sources

- The SANA-II layer, unit task, reboot hook, pcie.library glue and `tests/sanastress.c` come
  from [intelgigabit.device](https://github.com/AmigaPorts/intelgigabit.device) (MPL-2.0,
  revision `972e1b3`), which builds on virtionet.device, i219.device and bcm5720.device, all MPL-2.0.
- `src/devices.c` is written by hand; identifiers were checked against the pci.ids database.
- The few register offsets and bits in `include/private/registers.h` are hardware facts, checked
  against QEMU 10.0.0's `hw/net/rtl8139.c` (MIT-style licence) and, for the PHY status register of
  the gigabit chips, FreeBSD's `sys/dev/rl/if_rlreg.h`. No code was copied from either.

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
