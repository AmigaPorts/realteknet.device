/* SPDX-License-Identifier: MPL-2.0 */
#pragma once

#include "hardware.h"
#include <stdint.h>

enum {
    RTL_BUFFER_SIZE = 2048,
    RTL_DESCRIPTOR_SIZE = 16,
    RTL_RING_BYTES = RTL_DESCRIPTOR_SIZE * RTL_RING_COUNT,
    RTL_RX_RING = 0,
    RTL_TX_RING = RTL_RING_BYTES,
    RTL_RX_BUFFERS = 2 * RTL_RING_BYTES,
    RTL_TX_BUFFERS = RTL_RX_BUFFERS + RTL_RING_COUNT * RTL_BUFFER_SIZE,
    RTL_TALLY = RTL_TX_BUFFERS + RTL_RING_COUNT * RTL_BUFFER_SIZE, // 64-byte aligned
    RTL_TALLY_SIZE = 64,
    RTL_DMA_SIZE = RTL_TALLY + RTL_TALLY_SIZE,
    // Generous: descriptor rings need 256 bytes. 8139 mode uses RTL_RX_BUFFERS for its one buffer.
    RTL_DMA_ALIGN = 4096
};

BOOL rtlSetAddress(struct RtlHardware* nic, const UBYTE address[6]);
BOOL rtlQuiesce(struct RtlHardware* nic);
void rtlHalt(struct RtlHardware* nic);
BOOL rtlStart(struct RtlHardware* nic, const UBYTE address[6]);
BOOL rtlStop(struct RtlHardware* nic);
BOOL rtlUpdateLink(struct RtlHardware* nic);
BOOL rtlInterrupt(struct RtlHardware* nic);
BOOL rtlTransmit(struct RtlHardware* nic, unsigned length);
unsigned rtlTxCompleted(struct RtlHardware* nic);
// Whether the completed frame in this slot failed to go out.
BOOL rtlTxFailed(struct RtlHardware* nic, unsigned index);
// Returns -1 when nothing is pending, 0 for a bad frame, otherwise the frame length. A vanished
// controller is detected by rtlUpdateLink().
int rtlReceive(struct RtlHardware* nic, UBYTE** packet);
void rtlReleaseReceive(struct RtlHardware* nic);
// Add what the controller has counted since the last call to its counters. May wait.
void rtlSampleCounters(struct RtlHardware* nic);
UBYTE* rtlTxBuffer(struct RtlHardware* nic, unsigned index);
