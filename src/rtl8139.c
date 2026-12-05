/* SPDX-License-Identifier: MPL-2.0
 * The original 8139: the controller writes each frame, behind a four-byte header, into one
 * contiguous receive buffer used as a ring, and transmits from four slots taken in order.
 */
#include "internal.h"

enum {
    RECEIVE_RING = 32768,
    // The longest frame whose header is believed.
    RECEIVE_LONGEST = 2048,
    // With wrapping disabled a frame starting near the end runs on past it.
    RECEIVE_SLACK = 16 + RECEIVE_LONGEST,
    TRANSMIT_SLOTS = 4,
    // The read pointer register holds an offset 16 bytes behind the real one.
    CAPR_BIAS = 16,
};

_Static_assert(RECEIVE_RING + RECEIVE_SLACK <= RTL_TX_BUFFERS - RTL_RX_BUFFERS, "8139 receive buffer");

static void startReceiver(struct RtlHardware* nic)
{
    write8(nic, RTL_CHIP_CMD, RTL_CMD_TX_ENABLE | RTL_CMD_RX_ENABLE);
    write32(nic, RTL_RBSTART, nic->bus_address + RTL_RX_BUFFERS);
    write32(nic, RTL_RX_CONFIG,
        RTL_RCR_ACCEPT_ALL | RTL_RCR_WRAP | RTL_RCR_DMA_UNLIMITED | RTL_RCR_BUFFER_32K | RTL_RCR_NO_THRESHOLD);
    write16(nic, RTL_CAPR, (UWORD)-CAPR_BIAS);
    nic->rx_offset = 0;
}

BOOL buffer8139Start(struct RtlHardware* nic)
{
    nic->tx.size = TRANSMIT_SLOTS;
    // The configuration registers accept writes only once the engines are enabled.
    startReceiver(nic);
    write32(nic, RTL_TX_CONFIG, RTL_TCR_GAP | RTL_TCR_DMA_1024);
    write32(nic, RTL_MAR0, 0xffffffffUL);
    write32(nic, RTL_MAR0 + 4, 0xffffffffUL);
    return TRUE;
}

BOOL buffer8139Transmit(struct RtlHardware* nic, unsigned length)
{
    unsigned slot = nic->tx_producer;

    if ((slot + 1) % TRANSMIT_SLOTS == nic->tx_consumer) {
        return FALSE;
    }

    length = padFrame(rtlTxBuffer(nic, slot), length);
    nic->tx_producer = (slot + 1) % TRANSMIT_SLOTS;
    write32(nic, RTL_TSAD0 + 4 * slot, nic->bus_address + RTL_TX_BUFFERS + slot * RTL_BUFFER_SIZE);
    // Writing the size clears the OWN bit and starts the transfer.
    write32(nic, RTL_TSD0 + 4 * slot, RTL_TSD_EARLY_256 | length);
    return TRUE;
}

unsigned buffer8139TxCompleted(struct RtlHardware* nic)
{
    unsigned completed = 0;

    for (unsigned slot = nic->tx_consumer; slot != nic->tx_producer; slot = (slot + 1) % TRANSMIT_SLOTS) {
        ULONG status = read32(nic, RTL_TSD0 + 4 * slot);

        if (!(status & (RTL_TSD_OK | RTL_TSD_ABORTED | RTL_TSD_OUT_OF_WINDOW))) {
            break;
        }
        ++completed;
        nic->count.retries += (status & RTL_TSD_COLLISIONS) >> RTL_TSD_COLLISION_SHIFT;
        nic->count.fifo_underruns += !!(status & RTL_TSD_UNDERRUN);
        if (!(status & RTL_TSD_OK)) {
            // The transmitter stops here; later slots will not complete without a restart.
            nic->tx_halted = TRUE;
            break;
        }
    }
    return completed;
}

BOOL buffer8139TxFailed(struct RtlHardware* nic, unsigned index)
{
    return !(read32(nic, RTL_TSD0 + 4 * index) & RTL_TSD_OK);
}

int buffer8139Receive(struct RtlHardware* nic, UBYTE** packet)
{
    if (read8(nic, RTL_CHIP_CMD) & RTL_CMD_BUFFER_EMPTY) {
        return -1;
    }

    UBYTE* frame = nic->dma + RTL_RX_BUFFERS + nic->rx_offset;
    ULONG header = __builtin_bswap32(*(volatile ULONG*)frame);
    unsigned length = header >> 16;

    if (length == RTL_RX_IN_PROGRESS) {
        return -1;
    }

    // The length includes the CRC. A bad header leaves no way to find the next frame.
    if (!(header & RTL_RX_HEADER_OK) || length < ETHERNET_HEADER + ETHERNET_CRC || length > RECEIVE_LONGEST) {
        ++nic->count.rx_other_errors;
        write8(nic, RTL_CHIP_CMD, RTL_CMD_TX_ENABLE);
        startReceiver(nic);
        nic->rx_length = 0;
        return 0;
    }

    nic->rx_length = length;
    // A good frame that is merely too long is skipped; those queued behind it are kept.
    if (length > ETHERNET_MAXIMUM + ETHERNET_CRC) {
        ++nic->count.rx_length_errors;
        return 0;
    }
    *packet = frame + 4;
    return length - ETHERNET_CRC;
}

void buffer8139ReleaseReceive(struct RtlHardware* nic)
{
    if (!nic->rx_length) {
        return;
    }

    // Frames start on four-byte boundaries.
    nic->rx_offset = ((nic->rx_offset + 4UL + nic->rx_length + 3) & ~3UL) % RECEIVE_RING;
    nic->rx_length = 0;
    write16(nic, RTL_CAPR, (UWORD)(nic->rx_offset - CAPR_BIAS));
}
