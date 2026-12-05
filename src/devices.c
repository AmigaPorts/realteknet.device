/* SPDX-License-Identifier: MPL-2.0
 * Supported PCI identifiers, written by hand and checked against the pci.ids database.
 */
#include "hardware.h"

static const struct {
    UWORD device;
    UWORD family;
} devices[] = {
    {0x8136, RTL_PCIE_FAST},    // 810x PCI Express
    {0x8138, RTL_8139},         // 8139 CardBus
    {0x8139, RTL_8139},         // 8139, 8100 and, by revision, 8139C+
    {0x8161, RTL_GIGABIT_PCIE}, // 8111/8168/8411
    {0x8167, RTL_GIGABIT_PCI},  // 8110SC/8169SC
    {0x8168, RTL_GIGABIT_PCIE}, // 8111/8168/8411
    {0x8169, RTL_GIGABIT_PCI},  // 8169
};

enum RtlFamily rtlFamily(const struct pci_dev* device, UBYTE revision)
{
    if (!device || device->vendor != RTL_VENDOR || device->devclass != RTL_CLASS_ETHERNET) {
        return RTL_NONE;
    }

    for (unsigned i = 0; i < sizeof(devices) / sizeof(*devices); ++i) {
        if (devices[i].device != device->device) {
            continue;
        }
        if (device->device == 0x8139 && revision >= RTL_REVISION_CPLUS) {
            return RTL_8139CPLUS;
        }
        return devices[i].family;
    }

    return RTL_NONE;
}

BOOL rtlFamilyTested(enum RtlFamily family)
{
    return family == RTL_8139 || family == RTL_8139CPLUS;
}

// Code that has never run could leave a chip writing to memory anywhere, so it takes a
// deliberate build to bind those families. Move one into rtlFamilyTested() after it has run on
// real hardware. The 8139 families are there on the strength of emulator testing alone.
BOOL rtlFamilyEnabled(enum RtlFamily family)
{
#ifdef RTL_ENABLE_UNTESTED
    return family != RTL_NONE;
#else
    return rtlFamilyTested(family);
#endif
}
