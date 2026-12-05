/* SPDX-License-Identifier: MPL-2.0 */
#include "hardware.h"

#include <proto/exec.h>
#include <proto/pcie.h>
#include <stdio.h>

struct Library* PCIEBase;

int main(void)
{
    PCIEBase = OpenLibrary("pcie.library", 2);
    if (!PCIEBase) {
        return 20;
    }

    struct pci_dev* device = NULL;
    unsigned found = 0;
    int result = 0;

#ifdef RTL_ENABLE_UNTESTED
    puts("Experimental build: chip families that have never been run are enabled");
#endif

    while ((device = pci_find_class(RTL_CLASS_ETHERNET, device))) {
        if (device->vendor != RTL_VENDOR) {
            continue;
        }

        UBYTE revision = pci_read_config_byte(8, device);
        enum RtlFamily family = rtlFamily(device, revision);

        ++found;
        printf("%04x:%04x rev %02x %s\n", device->vendor, device->device, revision, rtlFamilyName(family));
        if (family == RTL_NONE) {
            continue;
        }
        if (!rtlFamilyEnabled(family)) {
            puts("  Not driven: this chip family has never been run, so this build leaves it alone");
            puts("  (the experimental build, RTL_ENABLE_UNTESTED=ON, will try it)");
            result = result ? result : 5;
            continue;
        }

        struct RtlHardware nic = {0};
        struct RtlLink link;

        if (openRtl(&nic, PCIEBase, device) && readRtlLink(&nic, &link)) {
            printf("  Chip version %08lx\n", nic.chip_version);
            printf("  MAC %02x:%02x:%02x:%02x:%02x:%02x\n", nic.mac[0], nic.mac[1], nic.mac[2], nic.mac[3], nic.mac[4],
                nic.mac[5]);
            if (link.up) {
                printf("  Link up, %u Mbit/s %s duplex\n", link.megabits, link.full_duplex ? "full" : "half");
            } else {
                puts("  Link down");
            }
        } else {
            puts("  Busy or unusable (in use by realteknet.device?)");
            result = 20;
        }
        closeRtl(&nic);
    }
    if (!found) {
        puts("No Realtek Ethernet controller found");
        result = 20;
    }

    CloseLibrary(PCIEBase);
    return result;
}
