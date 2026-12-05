/* SPDX-License-Identifier: MPL-2.0
 * Counters the controller keeps. The original 8139 has only a missed-frame register; its
 * transmit counts are taken from each slot's status in rtl8139.c. The 8139C+ and later write
 * a block of running totals to memory on request.
 */
#include "internal.h"

enum {
    DUMP_POLLS = 100,
    DUMP_POLL_MICROS = 10,
    MISSED_MASK = 0xffffff,
};

// Little-endian, as the controller writes it.
struct Dump {
    ULONG tx_ok[2], rx_ok[2], tx_errors[2];
    ULONG rx_errors;
    UWORD missed, align_errors;
    ULONG single_collisions, multiple_collisions;
    ULONG rx_unicast[2], rx_broadcast[2];
    ULONG rx_multicast;
    UWORD tx_aborted, underruns;
};

_Static_assert(sizeof(struct Dump) == RTL_TALLY_SIZE, "Realtek counter dump");

static BOOL dumpCounters(struct RtlHardware* nic, struct RtlTally* now)
{
    // A request that outlasted its wait is collected by a later call, not issued again.
    if (!nic->dumping) {
        write32(nic, RTL_DUMP_COUNTERS + 4, 0);
        write32(nic, RTL_DUMP_COUNTERS, (nic->bus_address + RTL_TALLY) | RTL_DUMP_START);
        nic->dumping = TRUE;
    }
    for (unsigned i = 0; read32(nic, RTL_DUMP_COUNTERS) & RTL_DUMP_START; ++i) {
        if (i == DUMP_POLLS) {
            return FALSE;
        }
        nic->delay(nic->context, DUMP_POLL_MICROS);
    }

    nic->dumping = FALSE;

    const volatile struct Dump* dump = (const volatile struct Dump*)(nic->dma + RTL_TALLY);

    now->rx_errors = __builtin_bswap32(dump->rx_errors);
    now->missed = __builtin_bswap16(dump->missed);
    now->align_errors = __builtin_bswap16(dump->align_errors);
    now->single_collisions = __builtin_bswap32(dump->single_collisions);
    now->multiple_collisions = __builtin_bswap32(dump->multiple_collisions);
    now->underruns = __builtin_bswap16(dump->underruns);
    return TRUE;
}

// The first call after rtlStart() only records where the counts start.
void rtlSampleCounters(struct RtlHardware* nic)
{
    // All ones means the controller has gone away.
    if (!nic->online || read32(nic, RTL_TX_CONFIG) == 0xffffffffUL) {
        return;
    }

    if (!usesRings(nic)) {
        ULONG missed = read32(nic, RTL_MISSED) & MISSED_MASK;

        write32(nic, RTL_MISSED, 0);
        if (nic->counting) {
            nic->count.rx_missed += missed;
        }
        nic->counting = TRUE;
        return;
    }

    struct RtlTally now;

    if (!dumpCounters(nic, &now)) {
        return;
    }

    if (nic->counting) {
        // Differences in the counter's own width survive it wrapping.
        nic->count.rx_missed += (UWORD)(now.missed - nic->tally.missed);
        nic->count.rx_align_errors += (UWORD)(now.align_errors - nic->tally.align_errors);
        nic->count.fifo_underruns += (UWORD)(now.underruns - nic->tally.underruns);
        nic->count.rx_hardware_bad += now.rx_errors - nic->tally.rx_errors;
        nic->count.single_collisions += now.single_collisions - nic->tally.single_collisions;
        nic->count.multiple_collisions += now.multiple_collisions - nic->tally.multiple_collisions;
    }
    nic->tally = now;
    nic->counting = TRUE;
    nic->dumps = TRUE;
}
