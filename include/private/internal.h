/* SPDX-License-Identifier: MPL-2.0 */
#pragma once

#include "registers.h"
#include "transport.h"

#define __NOLIBBASE__
#include <proto/pcie.h>

enum {
    ETHERNET_HEADER = 14,
    ETHERNET_MINIMUM = 60,
    ETHERNET_MAXIMUM = 1518,
    ETHERNET_CRC = 4,
};

static inline UBYTE read8(struct RtlHardware* nic, ULONG reg)
{
    struct Library* PCIEBase = nic->pci;

    return pci_inb(nic->registers + reg);
}

static inline UWORD read16(struct RtlHardware* nic, ULONG reg)
{
    struct Library* PCIEBase = nic->pci;

    return pci_inw(nic->registers + reg);
}

static inline ULONG read32(struct RtlHardware* nic, ULONG reg)
{
    struct Library* PCIEBase = nic->pci;

    return pci_inl(nic->registers + reg);
}

static inline void write8(struct RtlHardware* nic, ULONG reg, UBYTE value)
{
    struct Library* PCIEBase = nic->pci;

    pci_outb(value, nic->registers + reg);
}

static inline void write16(struct RtlHardware* nic, ULONG reg, UWORD value)
{
    struct Library* PCIEBase = nic->pci;

    pci_outw(value, nic->registers + reg);
}

static inline void write32(struct RtlHardware* nic, ULONG reg, ULONG value)
{
    struct Library* PCIEBase = nic->pci;

    pci_outl(value, nic->registers + reg);
}

// Everything but the original 8139 uses descriptor rings.
static inline BOOL usesRings(const struct RtlHardware* nic)
{
    return nic->family != RTL_8139;
}

// Pad a short frame; these controllers do not all pad by themselves.
static inline unsigned padFrame(UBYTE* data, unsigned length)
{
    while (length < ETHERNET_MINIMUM) {
        data[length++] = 0;
    }
    return length;
}

BOOL buffer8139Start(struct RtlHardware* nic);
BOOL buffer8139Transmit(struct RtlHardware* nic, unsigned length);
unsigned buffer8139TxCompleted(struct RtlHardware* nic);
BOOL buffer8139TxFailed(struct RtlHardware* nic, unsigned index);
int buffer8139Receive(struct RtlHardware* nic, UBYTE** packet);
void buffer8139ReleaseReceive(struct RtlHardware* nic);

BOOL ringStart(struct RtlHardware* nic);
BOOL ringTransmit(struct RtlHardware* nic, unsigned length);
unsigned ringTxCompleted(struct RtlHardware* nic);
BOOL ringTxFailed(struct RtlHardware* nic, unsigned index);
int ringReceive(struct RtlHardware* nic, UBYTE** packet);
void ringReleaseReceive(struct RtlHardware* nic);
