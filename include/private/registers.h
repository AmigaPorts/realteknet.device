/* SPDX-License-Identifier: MPL-2.0 */
#pragma once

// Only what the skeleton reads. See SOURCES.md; confirm anything added against a datasheet.
enum {
    RTL_IDR0 = 0x00,       // station address, six bytes
    RTL_INTR_MASK = 0x3c,  // 16 bit
    RTL_TX_CONFIG = 0x40,  // 32 bit; its upper bits identify the chip
    RTL_MEDIA_STATUS = 0x58, // 8139 family
    RTL_PHY_STATUS = 0x6c,   // 8169 family
    RTL_REGISTER_SPAN = 0x100,
    RTL_CHIP_VERSION_MASK = 0x7cc00000,
    RTL_MEDIA_LINK_FAIL = 0x04,
    RTL_MEDIA_SPEED_10 = 0x08,
    RTL_PHY_FULL_DUPLEX = 0x01,
    RTL_PHY_LINK = 0x02,
    RTL_PHY_10 = 0x04,
    RTL_PHY_100 = 0x08,
    RTL_PHY_1000 = 0x10,
    RTL_BASIC_MODE_CONTROL = 0x62, // 8139 family
    RTL_BMCR_FULL_DUPLEX = 0x0100,
};
