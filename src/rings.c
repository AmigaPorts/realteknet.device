/* SPDX-License-Identifier: MPL-2.0
 * Descriptor ring mode: one ring in each direction, with one buffer per frame. Used by the
 * 8139C+ and, with the differences marked below, by the 810x and gigabit chips. Only the
 * 8139C+ has been run (under emulation); the others are untested.
 */
#include "internal.h"

enum {
    GIGABIT_RX_LIMIT = 1536,
    MAX_TRANSMIT_THRESHOLD = 0x3f,
    CPLUS_LENGTH_MASK = 0x1fff,
    LONG_LENGTH_MASK = 0x3fff,
};

struct Descriptor {
    ULONG status, vlan, address, address_high;
};

_Static_assert(sizeof(struct Descriptor) == RTL_DESCRIPTOR_SIZE, "Realtek descriptor size");

static volatile struct Descriptor* descriptor(struct RtlHardware* nic, unsigned ring, unsigned index)
{
    return (volatile struct Descriptor*)(nic->dma + ring) + index;
}

static UWORD advance(UWORD index)
{
    return (index + 1) % RTL_RING_COUNT;
}

static ULONG endOfRing(unsigned index)
{
    return index == RTL_RING_COUNT - 1 ? RTL_DESC_END_OF_RING : 0;
}

static ULONG readStatus(volatile struct Descriptor* entry)
{
    return __builtin_bswap32(entry->status);
}

static void giveReceiveDescriptor(struct RtlHardware* nic, unsigned index)
{
    volatile struct Descriptor* entry = descriptor(nic, RTL_RX_RING, index);

    entry->vlan = 0;
    entry->address = __builtin_bswap32(nic->bus_address + RTL_RX_BUFFERS + index * RTL_BUFFER_SIZE);
    entry->address_high = 0;
    // Ownership goes last, so the controller never sees a half-written descriptor.
    entry->status = __builtin_bswap32(RTL_DESC_OWN | endOfRing(index) | RTL_BUFFER_SIZE);
}

static void setRingAddress(struct RtlHardware* nic, ULONG reg, ULONG ring)
{
    write32(nic, reg + 4, 0);
    write32(nic, reg, nic->bus_address + ring);
}

BOOL ringStart(struct RtlHardware* nic)
{
    nic->tx.size = RTL_RING_COUNT;
    for (unsigned i = 0; i < RTL_RING_COUNT; ++i) {
        volatile struct Descriptor* tx = descriptor(nic, RTL_TX_RING, i);

        giveReceiveDescriptor(nic, i);
        tx->vlan = 0;
        tx->address = __builtin_bswap32(nic->bus_address + RTL_TX_BUFFERS + i * RTL_BUFFER_SIZE);
        tx->address_high = 0;
        tx->status = __builtin_bswap32(endOfRing(i));
    }

    write8(nic, RTL_CFG9346, RTL_CFG9346_UNLOCK);

    UWORD mode = RTL_CPLUS_TX_ENABLE | RTL_CPLUS_RX_ENABLE;

    // Later chips keep chip-specific bits here; leave them, but no offloads or VLAN stripping.
    if (nic->family != RTL_8139CPLUS) {
        mode |= read16(nic, RTL_CPLUS_CMD) & ~(RTL_CPLUS_RX_CHECKSUM | RTL_CPLUS_VLAN_STRIP);
    }
    write16(nic, RTL_CPLUS_CMD, mode);
    setRingAddress(nic, RTL_RDSAR, RTL_RX_RING);
    setRingAddress(nic, RTL_TNPDS, RTL_TX_RING);
    if (nic->family != RTL_8139CPLUS) {
        write16(nic, RTL_RX_MAX_SIZE, GIGABIT_RX_LIMIT);
        write8(nic, RTL_ETTHR, MAX_TRANSMIT_THRESHOLD);
    }

    // The configuration registers accept writes only once the engines are enabled.
    write8(nic, RTL_CHIP_CMD, RTL_CMD_TX_ENABLE | RTL_CMD_RX_ENABLE);
    write32(nic, RTL_TX_CONFIG, RTL_TCR_GAP | RTL_TCR_DMA_1024);
    write32(nic, RTL_RX_CONFIG, RTL_RCR_ACCEPT_ALL | RTL_RCR_DMA_UNLIMITED | RTL_RCR_NO_THRESHOLD);
    write32(nic, RTL_MAR0, 0xffffffffUL);
    write32(nic, RTL_MAR0 + 4, 0xffffffffUL);
    write8(nic, RTL_CFG9346, RTL_CFG9346_LOCK);
    return TRUE;
}

BOOL ringTransmit(struct RtlHardware* nic, unsigned length)
{
    unsigned index = nic->tx_producer;

    if (advance(index) == nic->tx_consumer) {
        return FALSE;
    }

    length = padFrame(rtlTxBuffer(nic, index), length);
    nic->tx_producer = advance(index);
    descriptor(nic, RTL_TX_RING, index)->status =
        __builtin_bswap32(RTL_DESC_OWN | RTL_DESC_FIRST | RTL_DESC_LAST | endOfRing(index) | length);
    // The gigabit and 810x chips moved the transmit poll register.
    write8(nic, nic->family == RTL_8139CPLUS ? RTL_TPPOLL : RTL_TPPOLL_GIGABIT, RTL_TPPOLL_NORMAL);
    return TRUE;
}

unsigned ringTxCompleted(struct RtlHardware* nic)
{
    unsigned completed = 0;

    for (UWORD index = nic->tx_consumer; index != nic->tx_producer; index = advance(index)) {
        if (readStatus(descriptor(nic, RTL_TX_RING, index)) & RTL_DESC_OWN) {
            break;
        }
        ++completed;
    }
    return completed;
}

BOOL ringTxFailed(struct RtlHardware* nic, unsigned index)
{
    return !!(readStatus(descriptor(nic, RTL_TX_RING, index)) & RTL_DESC_TX_ERROR);
}

int ringReceive(struct RtlHardware* nic, UBYTE** packet)
{
    ULONG status = readStatus(descriptor(nic, RTL_RX_RING, nic->rx_consumer));

    if (status & RTL_DESC_OWN) {
        return -1;
    }

    // The later chips use a longer length field and report status one bit higher than the 8139C+.
    BOOL later = nic->family != RTL_8139CPLUS;
    unsigned length = status & (later ? LONG_LENGTH_MASK : CPLUS_LENGTH_MASK);
    ULONG error = later ? RTL_DESC_RX_ERROR << 1 : RTL_DESC_RX_ERROR;

    // A frame too long for one buffer arrives in pieces, none of which is both first and last.
    BOOL whole = (status & (RTL_DESC_FIRST | RTL_DESC_LAST)) == (RTL_DESC_FIRST | RTL_DESC_LAST);

    if (!whole) {
        ++nic->count.rx_fragmented;
        return 0;
    }
    if (status & error) {
        ++nic->count.rx_other_errors;
        return 0;
    }
    if (length < ETHERNET_HEADER + ETHERNET_CRC || length > ETHERNET_MAXIMUM + ETHERNET_CRC) {
        ++nic->count.rx_length_errors;
        return 0;
    }

    *packet = nic->dma + RTL_RX_BUFFERS + nic->rx_consumer * RTL_BUFFER_SIZE;
    return length - ETHERNET_CRC;
}

void ringReleaseReceive(struct RtlHardware* nic)
{
    giveReceiveDescriptor(nic, nic->rx_consumer);
    nic->rx_consumer = advance(nic->rx_consumer);
}
