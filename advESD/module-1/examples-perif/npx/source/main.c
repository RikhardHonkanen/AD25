/**
 * @file main.c
 * @author Faroch Mehri (faroch.mehri@ya.se)
 * @brief An example of using IAP(In Application Programming) and the NPX module.
 *        IAP enables runtime flash operations (e.g., reading, writing, erasing, and verifying flash memory)
 *        The NPX (NVM PRINCE Encryption and Decryption) module is used for on the fly encryption/decryption of data
 *        stored/restored in/from flash memory regions. Look at chapter 24 of the Security Reference Manual and
 *        https://mcuxpresso.nxp.com/mcuxsdk/latest/api/devices/MCXN236/index.html#cache-lpcac-cache-memory-controller
 *
 * @version 0.1
 * @date 2025-11-12
 *
 * @copyright Copyright (c) 2025
 *
 */
#include <stdio.h>
#include "board.h"
#include "fsl_npx.h"
#include "pin_mux.h"
#include "clock_config.h"
#include "fsl_cache_lpcac.h"
#include "fsl_mem_interface.h"
#include "fsl_debug_console.h"

// startAddress and endAddress is aligned to 32 KB.
// startAddress must be always 0xXXXXX000 and endAddress 0xXXXXXFFF
#define DATA_START_ADDR 0x00080000U
#define DATA_END_ADDR 0x00087FFFU
#define SECTOR_SIZE 0x2000U // 8 KB
#define DATA_SIZE 512       // 512B in Flash2

static inline bool memcmp_word(uint32_t *buffer, uint32_t value, size_t size)
{
    __ISB();
    __DSB();

    bool status = true;
    register uint32_t *ptr = buffer;

    while ((ptr - buffer) < (size / sizeof(value)))
    {
        if (0 != memcmp(ptr, &value, sizeof(uint32_t)))
        {
            status = false;
            break;
        }

        ptr++;
    }

    return status;
}

int main(void)
{
    BOARD_InitBootPins();
    BOARD_InitBootClocks();
    BOARD_InitDebugConsole();

    SDK_ALIGN(api_core_context_t api_core_ctx, 8);
    SDK_ALIGN(npx_region_config_t config, 8) = {0};
    const kp_api_init_param_t api_init_param = {
        .allocStart = 0x30010000U, // Allocate an area from RAM to store the configuration information,
                                   // such as temporary configuration buffers, runtime caches, etc
        .allocSize = 0x4000U       // 16 KB
    };

    config.startAddress = DATA_START_ADDR;
    config.endAddress = DATA_END_ADDR;
    config.subRegionEnable = 0;

    assert(kStatus_Success == API_Init(&api_core_ctx, &api_init_param));

    // Erase the memory block
    assert(kStatus_Success == MEM_Erase(&api_core_ctx, config.startAddress, SECTOR_SIZE, kMemoryInternal));

    // Set NPX region 0
    assert(kStatus_Success == NPX_SetRegion(NPX0, kNPX_Region0, config));

    // Load IV into the NPX registers.
    assert(kStatus_Success == NPX_SetRegionIV(NPX0, kNPX_Region0, (const uint8_t[8]){0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88}));

    // Enable NPX encryption/decryption
    NPX_EncryptEnable(NPX0);

    // Fill memory with data to be encrypted
    assert(kStatus_Success == MEM_Fill(&api_core_ctx, config.startAddress, DATA_SIZE, 0x12345678, kMemoryInternal));

    L1CACHE_InvalidateCodeCache(); // Clear the cache

    // Data shall match pattern as NPX do the On-the-Fly Encryption and Decryption
    // During write into memory in MEM_fill() data is encrypted and during read in memcmp_word it is decrypted
    assert(memcmp_word((uint32_t *)config.startAddress, 0x12345678, DATA_SIZE));

    NPX_EncryptDisable(NPX0); // Disable NPX On-the-Fly Encryption and Decryption

    L1CACHE_InvalidateCodeCache(); // Clear the cache

    // Data should not match pattern as NPX has been disabled
    assert(!memcmp_word((uint32_t *)config.startAddress, 0x12345678, DATA_SIZE));

    while (1)
    {
        __WFI();
    }

    return 0;
}
