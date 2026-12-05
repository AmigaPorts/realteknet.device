/* SPDX-License-Identifier: MPL-2.0 */
#pragma once

#include <exec/libraries.h>
#include <libraries/openpci.h>

enum {
    RTL_VENDOR = 0x10ec,
    RTL_CLASS_ETHERNET = 0x020000,
    RTL_RING_COUNT = 64,
    // PCI revision from which a 10ec:8139 is an 8139C+.
    RTL_REVISION_CPLUS = 0x20,
};

// Chip groups that differ in how the driver must treat them.
enum RtlFamily {
    RTL_NONE,
    RTL_8139,         // 8139 and 8100: one receive buffer, four transmit slots
    RTL_8139CPLUS,    // 8139C+: descriptor rings, 100 Mbit
    RTL_PCIE_FAST,    // 8101/8102/8103/8105/8106: descriptor rings, 100 Mbit PCI Express
    RTL_GIGABIT_PCI,  // 8169 and 8110
    RTL_GIGABIT_PCIE, // 8168, 8111 and 8411
};

struct RtlRing {
    UWORD size;
};

// Counted since the unit last came online, for S2_GETSPECIALSTATS.
struct NicCounters {
    // By the driver.
    ULONG interrupts, bad_multicast, tx_dropped;
    ULONG rx_length_errors, rx_fragmented, rx_other_errors, rx_buffer_errors;
    // By the controller; which of these it can supply depends on the family.
    ULONG rx_missed, rx_hardware_bad, rx_align_errors;
    ULONG retries, fifo_underruns, single_collisions, multiple_collisions;
};

// The running totals in a 8139C+ or later chip's counter dump, as last read.
struct RtlTally {
    ULONG rx_errors, single_collisions, multiple_collisions;
    UWORD missed, align_errors, underruns;
};

struct RtlHardware {
    struct Library* pci;
    struct pci_dev* device;
    struct Node owner;
    UBYTE* registers;
    enum RtlFamily family;
    UBYTE revision;     // PCI revision
    ULONG chip_version; // version bits of the transmit configuration register
    UBYTE mac[6];
    UBYTE* dma;
    ULONG bus_address;
    ULONG speed;
    BOOL online, engines, link;
    // The transmitter stopped on a failed frame and the controller must be restarted.
    BOOL tx_halted;
    // Supplied by the unit task before the controller is started or stopped.
    void* context;
    void (*delay)(void* context, ULONG micros);
    struct RtlRing tx;
    struct NicCounters count;
    struct RtlTally tally;
    // Whether tally holds a starting point, and whether the controller has ever supplied a dump.
    BOOL counting, dumps;
    // A counter dump has been requested and not yet collected.
    BOOL dumping;
    UWORD rx_consumer, tx_producer, tx_consumer;
    // 8139 mode: where the next frame starts in the receive buffer, and the one being delivered.
    UWORD rx_offset, rx_length;
};

struct RtlLink {
    BOOL up;
    BOOL full_duplex;
    UWORD megabits;
};

enum RtlFamily rtlFamily(const struct pci_dev* device, UBYTE revision);
const char* rtlFamilyName(enum RtlFamily family);
// The families bound by every build: those that pass under emulation.
BOOL rtlFamilyTested(enum RtlFamily family);
// Whether this build drives the family: RTL_ENABLE_UNTESTED adds the ones never run.
BOOL rtlFamilyEnabled(enum RtlFamily family);
BOOL openRtl(struct RtlHardware* nic, struct Library* pci, struct pci_dev* device);
void closeRtl(struct RtlHardware* nic);
BOOL readRtlLink(const struct RtlHardware* nic, struct RtlLink* link);
