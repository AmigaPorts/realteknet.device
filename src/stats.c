/* SPDX-License-Identifier: MPL-2.0
 * S2_GETSPECIALSTATS. A statistic this controller cannot measure is left out, not reported as zero.
 */
#include "device.h"
#include "specialstats.h"

struct Records {
    struct Sana2SpecialStatRecord* next;
    ULONG room, supplied;
};

static void add(struct Records* records, ULONG type, const char* name, ULONG count)
{
    if (records->supplied == records->room) {
        return;
    }

    records->next->Type = type;
    records->next->Count = count;
    records->next->String = (STRPTR)name;
    ++records->next;
    ++records->supplied;
}

void fillSpecialStats(struct RtlUnit* unit, struct Sana2SpecialStatHeader* header)
{
    const struct NicCounters* count = &unit->hardware.count;
    struct Records records = {(void*)(header + 1), header->RecordCountMax, 0};
    BOOL rings = unit->hardware.family != RTL_8139;
    // The 8139C+ and later give most counts only through a counter dump.
    BOOL dumps = rings && unit->hardware.dumps;

    add(&records, S2SS_ETHERNET_BADMULTICAST, "Bad multicasts", count->bad_multicast);
    if (!rings) {
        add(&records, S2SS_ETHERNET_RETRIES, "Retries", count->retries);
    }
    if (!rings || dumps) {
        add(&records, S2SS_ETHERNET_FIFO_UNDERRUNS, "FIFO underruns", count->fifo_underruns);
        add(&records, SS_RX_OVERRUNS, "rx_overruns", count->rx_missed);
    }
    add(&records, SS_RX_LENGTH_ERRORS, "rx_length_errors", count->rx_length_errors);
    if (rings) {
        add(&records, SS_RX_FRAGMENTED, "rx_fragmented", count->rx_fragmented);
    }
    add(&records, SS_RX_OTHER_ERRORS, "rx_other_errors", count->rx_other_errors);
    add(&records, SS_RX_ORPHAN, "rx_orphan", unit->stats.UnknownTypesReceived);
    add(&records, SS_RX_BUFFER_ERRORS, "rx_buffer_errors", count->rx_buffer_errors);
    add(&records, SS_TX_DROPPED, "tx_dropped", count->tx_dropped);
    add(&records, SS_INTERRUPTS, "irq0_count", count->interrupts);
    if (dumps) {
        add(&records, SS_HW_RX_ALIGN_ERR, "hw_rx_align_err", count->rx_align_errors);
        add(&records, SS_HW_TX_SINGLE_COL, "hw_tx_single_col", count->single_collisions);
        add(&records, SS_HW_TX_MULTI_COL, "hw_tx_multi_col", count->multiple_collisions);
    }

    header->RecordCountSupplied = records.supplied;
}
