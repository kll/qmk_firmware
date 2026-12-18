// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

// SAM4S EEFC partial-page programming requires 128-bit (16-byte) boundaries.
// QMK wear-leveling uses 8-byte write units; wear_leveling_sam4s_flash.c maps
// each 8-byte backing-store unit to its own dedicated 16-byte physical flash
// slot (2x physical footprint).
#ifndef BACKING_STORE_WRITE_SIZE
#    define BACKING_STORE_WRITE_SIZE 8
#endif

// Physical flash region: 16 KiB at 0x00478000..0x0047BFFF
//   - After the 464 KiB Kiibohd-offset firmware budget (0x00404000..0x00477FFF)
//   - Before Kiibohd's original 8 KiB settings area (0x0047E000..0x0047FFFF)
//   - Aligned to 8 KiB (16-page EPA16 erase boundary, page 960).
// With 2:1 slot mapping (8B logical unit -> 16B flash slot), 16 KiB physical
// flash provides 8 KiB of wear-leveling backing store (2x the 4 KiB logical size).
#ifndef WEAR_LEVELING_SAM4S_FLASH_BASE
#    define WEAR_LEVELING_SAM4S_FLASH_BASE 0x00478000U
#endif

#ifndef WEAR_LEVELING_LOGICAL_SIZE
#    define WEAR_LEVELING_LOGICAL_SIZE 4096
#endif

#ifndef WEAR_LEVELING_BACKING_SIZE
#    define WEAR_LEVELING_BACKING_SIZE 8192
#endif
