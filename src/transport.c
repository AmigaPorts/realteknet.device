/* SPDX-License-Identifier: MPL-2.0
 * Reset, interrupts, station address and link, common to every chip. Moving packets is done by
 * rtl8139.c (one receive buffer, four transmit slots) or rings.c (descriptor rings).
 */
#include "internal.h"

enum {
    RESET_POLLS = 800,
    POLL_MICROS = 100,
    HALT_POLLS = 10000,
    INTERRUPTS = RTL_INT_ROK | RTL_INT_RER | RTL_INT_TOK | RTL_INT_TER | RTL_INT_RX_OVERFLOW | RTL_INT_LINK_CHANGE |
        RTL_INT_RX_FIFO_OVERFLOW,
};

static void beginReset(struct RtlHardware* nic)
{
    write16(nic, RTL_INTR_MASK, 0);
    // Take an 8139C+ out of ring mode. The original 8139 has no such register, and later chips
    // keep chip-specific settings in it.
    if (nic->family == RTL_8139CPLUS) {
        write16(nic, RTL_CPLUS_CMD, 0);
    }
    write8(nic, RTL_CHIP_CMD, RTL_CMD_RESET);
}

// A software reset stops both DMA engines and leaves the PHY alone.
static BOOL reset(struct RtlHardware* nic)
{
    beginReset(nic);
    for (unsigned i = 0; i < RESET_POLLS; ++i) {
        if (!(read8(nic, RTL_CHIP_CMD) & RTL_CMD_RESET)) {
            write16(nic, RTL_INTR_STATUS, 0xffff);
            return TRUE;
        }
        nic->delay(nic->context, POLL_MICROS);
    }
    return FALSE;
}

BOOL rtlSetAddress(struct RtlHardware* nic, const UBYTE address[6])
{
    if (!nic->registers) {
        return FALSE;
    }

    ULONG low = (ULONG)address[0] | (ULONG)address[1] << 8 | (ULONG)address[2] << 16 | (ULONG)address[3] << 24;
    ULONG high = (ULONG)address[4] | (ULONG)address[5] << 8;

    // The ID registers take only 32-bit writes, with configuration writes unlocked.
    write8(nic, RTL_CFG9346, RTL_CFG9346_UNLOCK);
    write32(nic, RTL_IDR0, low);
    write32(nic, RTL_IDR0 + 4, high);
    write8(nic, RTL_CFG9346, RTL_CFG9346_LOCK);

    return read32(nic, RTL_IDR0) == low && (read32(nic, RTL_IDR0 + 4) & 0xffff) == high;
}

// Stop whatever firmware or an earlier user left running, before bus mastering is allowed.
BOOL rtlQuiesce(struct RtlHardware* nic)
{
    if (!nic->registers || !nic->delay) {
        return FALSE;
    }
    return reset(nic);
}

// Stop the controller on the way into a reboot: register accesses only, with no waiting on
// timer.device, so this may run with interrupts disabled.
void rtlHalt(struct RtlHardware* nic)
{
    if (!nic->device || !nic->registers) {
        return;
    }

    struct Library* PCIEBase = nic->pci;

    nic->online = FALSE;
    beginReset(nic);
    for (unsigned i = 0; i < HALT_POLLS && (read8(nic, RTL_CHIP_CMD) & RTL_CMD_RESET); ++i) {
    }
    // A reset need not reload the factory address, and the next system reads it from here.
    (void)rtlSetAddress(nic, nic->mac);

    // With bus mastering off the controller cannot reach memory, whatever else it does.
    pci_write_config_word(4, pci_read_config_word(4, nic->device) & ~4, nic->device);
}

BOOL rtlStart(struct RtlHardware* nic, const UBYTE address[6])
{
    if (!nic->dma || !nic->delay || nic->engines) {
        return FALSE;
    }

    nic->engines = TRUE;
    if (!reset(nic) || !rtlSetAddress(nic, address)) {
        return FALSE;
    }

    nic->rx_consumer = 0;
    nic->rx_offset = 0;
    nic->rx_length = 0;
    nic->tx_producer = 0;
    nic->tx_consumer = 0;
    nic->tx_halted = FALSE;
    nic->counting = FALSE;
    nic->dumping = FALSE;

    if (!(usesRings(nic) ? ringStart(nic) : buffer8139Start(nic))) {
        return FALSE;
    }

    nic->online = TRUE;
    rtlSampleCounters(nic);
    write16(nic, RTL_INTR_MASK, INTERRUPTS);
    return rtlUpdateLink(nic);
}

BOOL rtlStop(struct RtlHardware* nic)
{
    if (!nic->engines) {
        return TRUE;
    }

    // Resetting loses whatever has not been collected.
    rtlSampleCounters(nic);

    // Offline first, so the interrupt server cannot unmask again.
    nic->online = FALSE;
    write16(nic, RTL_INTR_MASK, 0);
    if (!reset(nic)) {
        return FALSE;
    }
    // A dump the reset did not cancel could still write to memory about to be released.
    if (nic->dumping && (read32(nic, RTL_DUMP_COUNTERS) & RTL_DUMP_START)) {
        return FALSE;
    }

    nic->dumping = FALSE;
    nic->engines = FALSE;
    (void)rtlSetAddress(nic, nic->mac);
    return TRUE;
}

BOOL rtlUpdateLink(struct RtlHardware* nic)
{
    struct RtlLink link;

    if (!readRtlLink(nic, &link)) {
        return FALSE;
    }

    nic->link = link.up;
    nic->speed = (ULONG)link.megabits * 1000000UL;
    return TRUE;
}

BOOL rtlInterrupt(struct RtlHardware* nic)
{
    if (!nic->online) {
        return FALSE;
    }

    UWORD status = read16(nic, RTL_INTR_STATUS);

    if (status == 0xffff || !(status & INTERRUPTS)) {
        return FALSE;
    }

    ++nic->count.interrupts;

    // A message-signalled interrupt is only raised again once nothing enabled is pending, so mask
    // while acknowledging: an event that slips in between then raises a new one on unmasking.
    write16(nic, RTL_INTR_MASK, 0);
    write16(nic, RTL_INTR_STATUS, status);
    write16(nic, RTL_INTR_MASK, INTERRUPTS);
    return TRUE;
}

BOOL rtlTransmit(struct RtlHardware* nic, unsigned length)
{
    if (!nic->online || length < ETHERNET_HEADER || length > ETHERNET_MAXIMUM) {
        return FALSE;
    }
    return usesRings(nic) ? ringTransmit(nic, length) : buffer8139Transmit(nic, length);
}

unsigned rtlTxCompleted(struct RtlHardware* nic)
{
    if (!nic->online) {
        return 0;
    }
    return usesRings(nic) ? ringTxCompleted(nic) : buffer8139TxCompleted(nic);
}

BOOL rtlTxFailed(struct RtlHardware* nic, unsigned index)
{
    if (!nic->online) {
        return FALSE;
    }
    return usesRings(nic) ? ringTxFailed(nic, index) : buffer8139TxFailed(nic, index);
}

int rtlReceive(struct RtlHardware* nic, UBYTE** packet)
{
    if (!nic->online) {
        return -1;
    }
    return usesRings(nic) ? ringReceive(nic, packet) : buffer8139Receive(nic, packet);
}

void rtlReleaseReceive(struct RtlHardware* nic)
{
    if (!nic->online) {
        return;
    }
    if (usesRings(nic)) {
        ringReleaseReceive(nic);
    } else {
        buffer8139ReleaseReceive(nic);
    }
}

UBYTE* rtlTxBuffer(struct RtlHardware* nic, unsigned index)
{
    return nic->dma + RTL_TX_BUFFERS + (index % RTL_RING_COUNT) * RTL_BUFFER_SIZE;
}
