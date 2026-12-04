/* SPDX-License-Identifier: MPL-2.0
 * Not implemented yet: see PLAN.md. rtlQuiesce() fails, so OpenDevice() fails cleanly and
 * bus mastering is never enabled.
 */
#include "transport.h"

BOOL rtlSetAddress(struct RtlHardware* nic, const UBYTE address[6])
{
    (void)nic;
    (void)address;
    return FALSE;
}

BOOL rtlQuiesce(struct RtlHardware* nic)
{
    (void)nic;
    return FALSE;
}

void rtlHalt(struct RtlHardware* nic)
{
    (void)nic;
}

BOOL rtlStart(struct RtlHardware* nic, const UBYTE address[6])
{
    (void)nic;
    (void)address;
    return FALSE;
}

BOOL rtlStop(struct RtlHardware* nic)
{
    return !nic->engines;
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
    (void)nic;
    return FALSE;
}

BOOL rtlTransmit(struct RtlHardware* nic, unsigned length)
{
    (void)nic;
    (void)length;
    return FALSE;
}

unsigned rtlTxCompleted(struct RtlHardware* nic)
{
    (void)nic;
    return 0;
}

int rtlReceive(struct RtlHardware* nic, UBYTE** packet)
{
    (void)nic;
    (void)packet;
    return -1;
}

void rtlReleaseReceive(struct RtlHardware* nic)
{
    (void)nic;
}

UBYTE* rtlTxBuffer(struct RtlHardware* nic, unsigned index)
{
    return nic->dma + RTL_TX_BUFFERS + (index % RTL_RING_COUNT) * RTL_BUFFER_SIZE;
}
