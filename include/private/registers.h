/* SPDX-License-Identifier: MPL-2.0 */
#pragma once

// Hardware facts only; see SOURCES.md for what they were checked against. Confirm anything added
// here against a datasheet or the emulated card.
enum {
    RTL_IDR0 = 0x00,     // station address, six bytes
    RTL_MAR0 = 0x08,     // multicast filter, eight bytes
    RTL_DUMP_COUNTERS = 0x10, // ring mode: counter dump address, 64 bit, and the command bit
    RTL_TSD0 = 0x10,     // 8139 mode: four transmit status registers
    RTL_TSAD0 = 0x20,    // 8139 mode: four transmit buffer addresses
    RTL_TNPDS = 0x20,    // ring mode: transmit descriptor ring address, 64 bit
    RTL_RBSTART = 0x30,  // 8139 mode: receive buffer address
    RTL_CHIP_CMD = 0x37, // 8 bit
    RTL_TPPOLL_GIGABIT = 0x38,
    RTL_CAPR = 0x38,      // 8139 mode: receive read pointer, 16 bit
    RTL_INTR_MASK = 0x3c, // 16 bit
    RTL_INTR_STATUS = 0x3e,
    RTL_TX_CONFIG = 0x40, // 32 bit; its upper bits identify the chip
    RTL_RX_CONFIG = 0x44,
    RTL_MISSED = 0x4c, // 8139 family: missed frames, 24 bits, cleared by writing
    RTL_CFG9346 = 0x50,
    RTL_MEDIA_STATUS = 0x58,       // 8139 family
    RTL_BASIC_MODE_CONTROL = 0x62, // 8139 family
    RTL_ADVERTISEMENT = 0x66,
    RTL_LINK_PARTNER = 0x68,
    RTL_PHY_STATUS = 0x6c, // 8169 family
    RTL_TPPOLL = 0xd9,     // 8139C+
    RTL_RX_MAX_SIZE = 0xda,
    RTL_CPLUS_CMD = 0xe0,
    RTL_RDSAR = 0xe4, // ring mode: receive descriptor ring address, 64 bit
    RTL_ETTHR = 0xec,
    RTL_REGISTER_SPAN = 0x100,

    RTL_CMD_BUFFER_EMPTY = 0x01,
    RTL_CMD_TX_ENABLE = 0x04,
    RTL_CMD_RX_ENABLE = 0x08,
    RTL_CMD_RESET = 0x10,

    RTL_INT_ROK = 0x0001,
    RTL_INT_RER = 0x0002,
    RTL_INT_TOK = 0x0004,
    RTL_INT_TER = 0x0008,
    RTL_INT_RX_OVERFLOW = 0x0010, // 8139 buffer overflow; no receive descriptor in ring mode
    RTL_INT_LINK_CHANGE = 0x0020,
    RTL_INT_RX_FIFO_OVERFLOW = 0x0040,

    RTL_CFG9346_UNLOCK = 0xc0,
    RTL_CFG9346_LOCK = 0x00,

    // Accept every frame: the SANA-II layer filters addresses for each opener.
    RTL_RCR_ACCEPT_ALL = 0x0f,
    RTL_RCR_WRAP = 0x80,           // 8139 mode: write past the end rather than split a frame
    RTL_RCR_DMA_UNLIMITED = 0x700, // burst size
    RTL_RCR_BUFFER_32K = 0x1000,   // 8139 mode
    RTL_RCR_NO_THRESHOLD = 0xe000, // store a whole frame before DMA
    RTL_TCR_GAP = 0x03000000,
    RTL_TCR_DMA_1024 = 0x600,

    RTL_CPLUS_TX_ENABLE = 0x0001,
    RTL_CPLUS_RX_ENABLE = 0x0002,
    RTL_CPLUS_RX_CHECKSUM = 0x0020,
    RTL_CPLUS_VLAN_STRIP = 0x0040,
    RTL_TPPOLL_NORMAL = 0x40,

    // 8139 mode transmit status and receive header.
    RTL_TSD_OWN = 0x2000,
    RTL_TSD_UNDERRUN = 0x4000,
    RTL_TSD_OK = 0x8000,
    RTL_TSD_COLLISIONS = 0x0f000000, // retries before the frame went out or was given up
    RTL_TSD_COLLISION_SHIFT = 24,
    RTL_DUMP_START = 0x08,
    RTL_TSD_OUT_OF_WINDOW = 0x20000000,
    RTL_TSD_ABORTED = 0x40000000,
    RTL_TSD_EARLY_256 = 8 << 16,
    RTL_RX_HEADER_OK = 0x0001,
    RTL_RX_IN_PROGRESS = 0xfff0, // header length while the frame is still being copied

    RTL_MEDIA_LINK_FAIL = 0x04,
    RTL_MEDIA_SPEED_10 = 0x08,
    RTL_PHY_FULL_DUPLEX = 0x01,
    RTL_PHY_LINK = 0x02,
    RTL_PHY_10 = 0x04,
    RTL_PHY_100 = 0x08,
    RTL_PHY_1000 = 0x10,
    RTL_BMCR_FULL_DUPLEX = 0x0100,
    RTL_BMCR_AUTONEGOTIATE = 0x1000,
    RTL_ABILITY_10_FULL = 0x0040,
    RTL_ABILITY_100_FULL = 0x0100,

    RTL_CHIP_VERSION_MASK = 0x7cc00000,
};

// Ring mode descriptor bits.
#define RTL_DESC_OWN 0x80000000UL
#define RTL_DESC_END_OF_RING 0x40000000UL
#define RTL_DESC_FIRST 0x20000000UL
#define RTL_DESC_LAST 0x10000000UL
// Receive error summary. All but the 8139C+ report receive status one bit higher.
#define RTL_DESC_RX_ERROR 0x00100000UL
#define RTL_DESC_TX_ERROR 0x00800000UL
