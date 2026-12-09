/**
 * @file main.c
 * @author Faroch Mehri (faroch.mehri@ya.se)
 * @brief An example of programming the flash memory.
 *
 * @version 0.1
 * @date 2025-11-12
 *
 * @copyright Copyright (c) 2025
 *
 */
#include <stdio.h>
#include "board.h"
#include "pin_mux.h"
#include "fsl_flash.h"
#include "clock_config.h"
#include "fsl_debug_console.h"

#define BUFFER_LENGTH 4

int main(void)
{
    BOARD_InitBootPins();
    BOARD_InitBootClocks();
    BOARD_InitDebugConsole();

    flash_config_t flash;

    assert(kStatus_Success == FLASH_Init(&flash));

    uint32_t base_address = 0, total_size = 0;
    uint32_t sector_size = 0; // Sector Size (or Erase Block Size) is the smallest unit that can be erased in a single operation.
    uint32_t page_size = 0; // Page Size is the smallest unit that can be programmed (written to).

    assert(kStatus_Success == FLASH_GetProperty(&flash, kFLASH_PropertyPflashBlockBaseAddr, &base_address));
    assert(kStatus_Success == FLASH_GetProperty(&flash, kFLASH_PropertyPflashSectorSize, &sector_size));
    assert(kStatus_Success == FLASH_GetProperty(&flash, kFLASH_PropertyPflashTotalSize, &total_size));
    assert(kStatus_Success == FLASH_GetProperty(&flash, kFLASH_PropertyPflashPageSize, &page_size));

    printf("\r\nFlash Memory = {Address: 0x%lX, Total Size: %lu KB, Sector Size: %lu KB, Page Size: %lu B}\r\n",
               base_address, total_size / 1024, sector_size / 1024, page_size);

    // The sector before the last sector
    uint32_t address = base_address + total_size - 2 * sector_size;

    printf("\r\nErase a sector of flash.");
    assert(kStatus_Success == FLASH_Erase(&flash, address, sector_size, kFLASH_ApiEraseKey));

    printf("\r\nVerify if the given flash range is successfully erased.");
    assert(kStatus_Success == FLASH_VerifyErase(&flash, address, sector_size));

    uint32_t buffer[BUFFER_LENGTH] = {1, 2, 3, 4};

    printf("\r\nStart programming specified flash region.");
    assert(kStatus_Success == FLASH_Program(&flash, address, (uint8_t *)buffer, sizeof(buffer)));

    uint32_t failed_address, failed_data;
    printf("\r\nVerify if the given flash region is successfully programmed with given data.");
    assert(kStatus_Success == FLASH_VerifyProgram(&flash, address, sizeof(buffer), (const uint8_t *)buffer, &failed_address, &failed_data));

    printf("\r\nVerify programming by reading back from flash directly.");
    for (uint32_t i = 0; i < BUFFER_LENGTH; i++)
    {
    	assert(buffer[i] == *(volatile uint32_t *)(address + i * sizeof(uint32_t)));
    }
    printf("\r\nSuccessfully programmed and verified location: 0x%X - 0x%X\r\n", address, (address + sizeof(buffer)));

    assert(kStatus_Success == FLASH_Erase(&flash, address, sector_size, kFLASH_ApiEraseKey));

    assert(kStatus_Success == FLASH_Deinit(&flash));

    while(1)
    {
    	__NOP();
    }

    return 0 ;
}
