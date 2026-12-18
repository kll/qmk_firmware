// SPDX-License-Identifier: GPL-2.0-or-later
#include <hal.h>
#include <stdbool.h>
#include <stdint.h>

#include "compiler_support.h"
#include "wear_leveling.h"
#include "wear_leveling_sam4s_flash_config.h"
#include "wear_leveling_internal.h"

#define SAM4S_FLASH_ORIGIN 0x00400000U
#define SAM4S_FLASH_END 0x00480000U
#define SAM4S_FLASH_PAGE_SIZE 512U
#define SAM4S_FLASH_PAGE_WORDS (SAM4S_FLASH_PAGE_SIZE / sizeof(uint32_t))
#define SAM4S_FLASH_LOCK_REGION_SIZE 8192U
// Each 8-byte wear-leveling unit occupies one 16-byte (128-bit) flash slot so
// partial-page programming never writes the same 128-bit flash word twice.
#define SAM4S_FLASH_SLOT_BYTES 16U
#define SAM4S_FLASH_SLOT_WORDS (SAM4S_FLASH_SLOT_BYTES / sizeof(uint32_t))
#define SAM4S_PHYSICAL_BACKING_SIZE (WEAR_LEVELING_BACKING_SIZE * 2U)
// Per SAM4S errata, EPA4 and EPA32 do not take effect; use EPA16 (8 KiB).
#define SAM4S_ERASE_PAGES_16_ARG 2U
#define SAM4S_ERASE_BLOCK_PAGES 16U
#define SAM4S_ERASE_BLOCK_SIZE (SAM4S_ERASE_BLOCK_PAGES * SAM4S_FLASH_PAGE_SIZE)
#define SAM4S_EEFC_ERROR_FLAGS (EEFC_FSR_FLOCKE | EEFC_FSR_FCMDE | EEFC_FSR_FLERR)

STATIC_ASSERT(BACKING_STORE_WRITE_SIZE == 8, "SAM4S wear-leveling uses 8-byte units mapped to 16-byte flash slots");
STATIC_ASSERT(WEAR_LEVELING_SAM4S_FLASH_BASE >= 0x00404000U, "EEPROM base must not overlap Kiibohd bootloader");
STATIC_ASSERT((WEAR_LEVELING_SAM4S_FLASH_BASE - SAM4S_FLASH_ORIGIN) % SAM4S_ERASE_BLOCK_SIZE == 0, "EEPROM base must be 8 KiB aligned for EPA16");
STATIC_ASSERT(SAM4S_PHYSICAL_BACKING_SIZE % SAM4S_ERASE_BLOCK_SIZE == 0, "Physical EEPROM flash size must be a multiple of 8 KiB");
STATIC_ASSERT(WEAR_LEVELING_SAM4S_FLASH_BASE + SAM4S_PHYSICAL_BACKING_SIZE <= SAM4S_FLASH_END, "Physical EEPROM flash region exceeds 512 KiB flash");

static void sam4s_feed_watchdog(void) {
    const uint32_t mode = WDT->WDT_MR;
    if (!(mode & WDT_MR_WDDIS) && ((mode & WDT_MR_WDD_Msk) >> WDT_MR_WDD_Pos) >= (mode & WDT_MR_WDV_Msk)) {
        WDT->WDT_CR = WDT_CR_KEY_PASSWD | WDT_CR_WDRSTT;
    }
}

/* Must execute from SRAM because SAM4S8B/C has a single flash plane. */
static uint32_t __attribute__((noinline, long_call, section(".ramtext"))) sam4s_efc_perform_fcr(uint32_t fcr) {
    uint32_t fsr;
    EFC0->EEFC_FCR = fcr;
    do {
        fsr = EFC0->EEFC_FSR;
    } while ((fsr & EEFC_FSR_FRDY) == 0U);
    __DSB();
    __ISB();
    return fsr & SAM4S_EEFC_ERROR_FLAGS;
}

static uint32_t sam4s_efc_command(uint32_t cmd, uint32_t arg) {
    sam4s_feed_watchdog();
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    uint32_t err = sam4s_efc_perform_fcr(EEFC_FCR_FKEY_PASSWD | EEFC_FCR_FARG(arg) | (cmd & EEFC_FCR_FCMD_Msk));
    if (primask == 0U) {
        __enable_irq();
    }
    return err;
}

bool backing_store_init(void) {
    return true;
}

bool backing_store_unlock(void) {
    const uint32_t first_page = (WEAR_LEVELING_SAM4S_FLASH_BASE - SAM4S_FLASH_ORIGIN) / SAM4S_FLASH_PAGE_SIZE;
    const uint32_t num_blocks = SAM4S_PHYSICAL_BACKING_SIZE / SAM4S_FLASH_LOCK_REGION_SIZE;

    for (uint32_t b = 0; b < num_blocks; ++b) {
        const uint32_t page = first_page + (b * (SAM4S_FLASH_LOCK_REGION_SIZE / SAM4S_FLASH_PAGE_SIZE));
        if (sam4s_efc_command(EEFC_FCR_FCMD_CLB, page) != 0U) {
            return false;
        }
    }
    return true;
}

bool backing_store_lock(void) {
    return true;
}

bool backing_store_erase(void) {
    const uint32_t first_page = (WEAR_LEVELING_SAM4S_FLASH_BASE - SAM4S_FLASH_ORIGIN) / SAM4S_FLASH_PAGE_SIZE;
    const uint32_t num_blocks = SAM4S_PHYSICAL_BACKING_SIZE / SAM4S_ERASE_BLOCK_SIZE;

    for (uint32_t b = 0; b < num_blocks; ++b) {
        const uint32_t page = first_page + (b * SAM4S_ERASE_BLOCK_PAGES);
        if (sam4s_efc_command(EEFC_FCR_FCMD_EPA, page | SAM4S_ERASE_PAGES_16_ARG) != 0U) {
            return false;
        }
    }
    return true;
}

bool backing_store_write(uint32_t address, backing_store_int_t value) {
    return backing_store_write_bulk(address, &value, 1);
}

bool backing_store_write_bulk(uint32_t address, backing_store_int_t *values, size_t item_count) {
    if (item_count == 0U) {
        return true;
    }
    if ((address & (sizeof(backing_store_int_t) - 1U)) != 0U || address >= WEAR_LEVELING_BACKING_SIZE || item_count > (WEAR_LEVELING_BACKING_SIZE - address) / sizeof(backing_store_int_t)) {
        return false;
    }

    size_t idx = 0U;
    while (idx < item_count) {
        const uint32_t phys_addr   = WEAR_LEVELING_SAM4S_FLASH_BASE + (address * 2U) + (uint32_t)(idx * SAM4S_FLASH_SLOT_BYTES);
        const uint32_t page_idx    = (phys_addr - SAM4S_FLASH_ORIGIN) / SAM4S_FLASH_PAGE_SIZE;
        const uint32_t page_base   = SAM4S_FLASH_ORIGIN + (page_idx * SAM4S_FLASH_PAGE_SIZE);
        const uint32_t first_slot  = (phys_addr - page_base) / SAM4S_FLASH_SLOT_BYTES;
        const uint32_t slots_left  = (SAM4S_FLASH_PAGE_SIZE / SAM4S_FLASH_SLOT_BYTES) - first_slot;
        size_t         batch_count = item_count - idx;
        if (batch_count > slots_left) {
            batch_count = slots_left;
        }

        // Fill the 512-byte latch buffer with 0xFFFFFFFF for untouched 128-bit slots.
        sam4s_feed_watchdog();
        uint32_t primask = __get_PRIMASK();
        __disable_irq();

        volatile uint32_t *latch      = (volatile uint32_t *)page_base;
        const uint32_t     first_word = first_slot * SAM4S_FLASH_SLOT_WORDS;
        for (uint32_t w = 0; w < first_word; ++w) {
            latch[w] = 0xFFFFFFFFU;
        }
        for (size_t k = 0; k < batch_count; ++k) {
            const uint64_t inv   = ~values[idx + k];
            const uint32_t basew = first_word + (uint32_t)(k * SAM4S_FLASH_SLOT_WORDS);
            latch[basew + 0U]    = (uint32_t)(inv & 0xFFFFFFFFU);
            latch[basew + 1U]    = (uint32_t)(inv >> 32);
            latch[basew + 2U]    = 0xFFFFFFFFU;
            latch[basew + 3U]    = 0xFFFFFFFFU;
        }
        const uint32_t end_word = first_word + (uint32_t)(batch_count * SAM4S_FLASH_SLOT_WORDS);
        for (uint32_t w = end_word; w < SAM4S_FLASH_PAGE_WORDS; ++w) {
            latch[w] = 0xFFFFFFFFU;
        }
        __DSB();

        uint32_t err = sam4s_efc_perform_fcr(EEFC_FCR_FKEY_PASSWD | EEFC_FCR_FARG(page_idx) | EEFC_FCR_FCMD_WP);
        if (primask == 0U) {
            __enable_irq();
        }
        if (err != 0U) {
            return false;
        }
        idx += batch_count;
    }

    return true;
}

bool backing_store_read(uint32_t address, backing_store_int_t *value) {
    return backing_store_read_bulk(address, value, 1);
}

bool backing_store_read_bulk(uint32_t address, backing_store_int_t *values, size_t item_count) {
    if ((address & (sizeof(backing_store_int_t) - 1U)) != 0U || address >= WEAR_LEVELING_BACKING_SIZE || item_count > (WEAR_LEVELING_BACKING_SIZE - address) / sizeof(backing_store_int_t)) {
        return false;
    }
    const uint32_t base_addr = WEAR_LEVELING_SAM4S_FLASH_BASE + (address * 2U);
    for (size_t i = 0; i < item_count; ++i) {
        const volatile uint32_t *slot = (const volatile uint32_t *)(base_addr + (uint32_t)(i * SAM4S_FLASH_SLOT_BYTES));
        const uint64_t           raw  = ((uint64_t)slot[1] << 32) | (uint64_t)slot[0];
        values[i]                     = ~raw;
    }
    return true;
}
