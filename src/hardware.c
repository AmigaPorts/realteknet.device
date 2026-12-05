/* SPDX-License-Identifier: MPL-2.0 */
#include "hardware.h"
#include "registers.h"

#include <libraries/pcitags.h>
#define __NOLIBBASE__
#include <proto/pcie.h>

const char* rtlFamilyName(enum RtlFamily family)
{
    switch (family) {
        case RTL_8139:
            return "8139 (Fast Ethernet)";
        case RTL_8139CPLUS:
            return "8139C+ (Fast Ethernet)";
        case RTL_PCIE_FAST:
            return "810x (PCI Express Fast Ethernet)";
        case RTL_GIGABIT_PCI:
            return "8169/8110 (PCI gigabit)";
        case RTL_GIGABIT_PCIE:
            return "8168/8111 (PCI Express gigabit)";
        default:
            return "unsupported";
    }
}

static BOOL reportsPhyStatus(enum RtlFamily family)
{
    return family == RTL_PCIE_FAST || family == RTL_GIGABIT_PCI || family == RTL_GIGABIT_PCIE;
}

// The register block sits in a different BAR from chip to chip: take the first memory one.
static BOOL findRegisters(struct Library* PCIEBase, struct pci_dev* device, ULONG* address, ULONG* size)
{
    for (unsigned bar = 0; bar < 6; ++bar) {
        ULONG flags = 0;
        struct TagItem tags[] = {{PRM_MemoryAddr0 + bar, (ULONG)address}, {PRM_MemorySize0 + bar, (ULONG)size},
            {PRM_MemoryFlags0 + bar, (ULONG)&flags}, {TAG_DONE, 0}};

        *address = *size = 0;
        if (GetBoardAttrsA(device, tags) == 3 && *address && *size >= RTL_REGISTER_SPAN && !(flags & 1)) {
            return TRUE;
        }
    }
    return FALSE;
}

BOOL openRtl(struct RtlHardware* nic, struct Library* PCIEBase, struct pci_dev* device)
{
    if (!nic || nic->device || !PCIEBase || !device) {
        return FALSE;
    }

    UBYTE revision = pci_read_config_byte(8, device);
    enum RtlFamily family = rtlFamily(device, revision);
    ULONG address, size;

#ifdef RTL_TEST_FORCE_8139
    // Emulation only: QEMU's card is always a C+, which also runs the original mode.
    if (family == RTL_8139CPLUS) {
        family = RTL_8139;
    }
#endif

    if (!rtlFamilyEnabled(family) || !(pci_read_config_word(4, device) & 2) ||
        !findRegisters(PCIEBase, device, &address, &size)) {
        return FALSE;
    }

    nic->owner.ln_Name = "realteknet.device";
    struct TagItem owner[] = {{PRM_BoardOwner, (ULONG)&nic->owner}, {TAG_DONE, 0}};

    if (!SetBoardAttrsA(device, owner)) {
        return FALSE;
    }

    nic->pci = PCIEBase;
    nic->device = device;
    nic->family = family;
    nic->revision = revision;
    ULONG bus = (ULONG)pci_logic_to_physic_addr((APTR)address, device);

    nic->registers = bus ? ObtainPCIRegion(device, bus, size) : NULL;
    if (!nic->registers) {
        closeRtl(nic);
        return FALSE;
    }

    // Nothing may interrupt until the rings exist.
    pci_outw(0, nic->registers + RTL_INTR_MASK);
    nic->chip_version = pci_inl(nic->registers + RTL_TX_CONFIG) & RTL_CHIP_VERSION_MASK;

    // The chip loads its station address from EEPROM or efuse into the ID registers.
    UBYTE any = 0, all = 0xff;

    for (unsigned i = 0; i < 6; ++i) {
        nic->mac[i] = pci_inb(nic->registers + RTL_IDR0 + i);
        any |= nic->mac[i];
        all &= nic->mac[i];
    }
    if (!any || all == 0xff || (nic->mac[0] & 1)) {
        closeRtl(nic);
        return FALSE;
    }
    return TRUE;
}

void closeRtl(struct RtlHardware* nic)
{
    if (nic && nic->device) {
        struct Library* PCIEBase = nic->pci;

        if (nic->registers) {
            ReleasePCIRegion(nic->device, nic->registers);
        }

        struct TagItem owner[] = {{PRM_BoardOwner, 0}, {TAG_DONE, 0}};

        SetBoardAttrsA(nic->device, owner);
        nic->device = NULL;
        nic->registers = NULL;
    }
}

BOOL readRtlLink(const struct RtlHardware* nic, struct RtlLink* link)
{
    if (!nic || !nic->registers || !link) {
        return FALSE;
    }

    struct Library* PCIEBase = nic->pci;

    // All ones means the controller has gone away.
    if (pci_inl(nic->registers + RTL_TX_CONFIG) == 0xffffffffUL) {
        return FALSE;
    }

    link->megabits = 0;
    link->full_duplex = FALSE;
    if (reportsPhyStatus(nic->family)) {
        UBYTE status = pci_inb(nic->registers + RTL_PHY_STATUS);

        link->up = !!(status & RTL_PHY_LINK);
        if (link->up) {
            link->megabits = (status & RTL_PHY_1000) ? 1000 : (status & RTL_PHY_100) ? 100 : 10;
            link->full_duplex = !!(status & (RTL_PHY_FULL_DUPLEX | RTL_PHY_1000));
        }
    } else {
        UBYTE status = pci_inb(nic->registers + RTL_MEDIA_STATUS);

        link->up = !(status & RTL_MEDIA_LINK_FAIL);
        if (link->up) {
            link->megabits = (status & RTL_MEDIA_SPEED_10) ? 10 : 100;
            UWORD control = pci_inw(nic->registers + RTL_BASIC_MODE_CONTROL);

            // With auto-negotiation the control register does not show what was agreed.
            if (control & RTL_BMCR_AUTONEGOTIATE) {
                UWORD common =
                    pci_inw(nic->registers + RTL_ADVERTISEMENT) & pci_inw(nic->registers + RTL_LINK_PARTNER);

                link->full_duplex = !!(common & (link->megabits == 100 ? RTL_ABILITY_100_FULL : RTL_ABILITY_10_FULL));
            } else {
                link->full_duplex = !!(control & RTL_BMCR_FULL_DUPLEX);
            }
        }
    }
    return TRUE;
}
