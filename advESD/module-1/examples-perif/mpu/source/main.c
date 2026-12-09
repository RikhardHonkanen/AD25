/**
 * @file main.c
 * @author Faroch Mehri (faroch.mehri@ya.se)
 * @brief An example of using the Arm Cortex-M33 MPU.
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
#include "clock_config.h"
#include "fsl_debug_console.h"
#include "fsl_device_registers.h"

#define REGION 0
#define REGION_BASE 0x04000000 // The SRAM2 base address
#define REGION_LIMIT (REGION_BASE + 0x00000100 - 1) // 256 Bytes

// Defines specific cache and transient behavior for a Normal Memory region
// Non-Transient: 1 means the data is likely to be reused and should stay in the cache. 0 means it is transient (used once)
// Write-Back: 1 writes data primarily to the cache for maximum performance. 0 writes immediately to both cache and main memory.
// Read Allocation: if the CPU tries to read data not in the cache, a cache line is allocated and the data is fetched into the cache. 0 disables allocation on read miss.
// Write Allocation: If the CPU tries to write data not currently in the cache, a cache line is allocated first. 0 means the write goes straight to main memory without allocating a cache line
#define MEMORY_ATTRIBUTE_INDEX ARM_MPU_ATTR_MEMORY_(0, 0, 0, 0) // Non-cacheable

void MemManage_Handler(void)
{
    printf("\r\n*** MPU Violation Detected ***\r\n");

    while (1)
    {
    	;
    }
}

int main(void)
{
    BOARD_InitBootPins();
    BOARD_InitBootClocks();
    BOARD_InitDebugConsole();

    ARM_MPU_Disable(); // Disable MPU during configuration

    // Region 0: The region SRAM2: RW, NX
    ARM_MPU_SetRegion(REGION,
            ARM_MPU_RBAR(REGION_BASE, ARM_MPU_SH_NON, ARM_MPU_AP_RW, ARM_MPU_AP_PO, ARM_MPU_XN),
            ARM_MPU_RLAR(REGION_LIMIT, MEMORY_ATTRIBUTE_INDEX)
    );

    ARM_MPU_Enable(MPU_CTRL_PRIVDEFENA_Msk); // Enable the MPU for privileged software

    // Inside the region
    volatile uint32_t *data = (volatile uint32_t *)REGION_BASE;
    *data = 0x12345678;
    printf("0x%08X\r\n", *data);

    ARM_MPU_Disable(); // Disable MPU during configuration

    ARM_MPU_ClrRegion(REGION); // Clear the region

    // Region 0: The region SRAM2: RO, NX
    ARM_MPU_SetRegion(REGION,
            ARM_MPU_RBAR(REGION_BASE, ARM_MPU_SH_NON, ARM_MPU_AP_RO, ARM_MPU_AP_PO, ARM_MPU_XN),
            ARM_MPU_RLAR(REGION_LIMIT, MEMORY_ATTRIBUTE_INDEX)
    );

    ARM_MPU_Enable(MPU_CTRL_PRIVDEFENA_Msk); // Enable the MPU for privileged software

    printf("0x%08X\r\n", *data);

    *data = 0xAABBCCDD; // It shall trigger MemManage fault

    while(1)
    {
    	;
    }

    return 0 ;
}
