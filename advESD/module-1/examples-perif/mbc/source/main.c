/**
 * @file main.c
 * @author Faroch Mehri (faroch.mehri@ya.se)
 * @brief An example of using the MBC(Memory Block Checker). Look at chapter 21 in the Security Reference Manual and
 *        https://mcuxpresso.nxp.com/mcuxsdk/latest/api/devices/MCXN236/index.html#trdc-trusted-resource-domain-controller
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
#include "fsl_trdc.h"
#include "clock_config.h"
#include "fsl_debug_console.h"

#define MBC_SLAVE_INDEX 0 // Main Flash
#define MBC_MEMORY_BLOCK_INDEX 8
#define MBC_MEMORY_BLOCK_SIZE 0x8000
#define MBC_ACCESS_CONTROL_POLICY_INDEX 5
#define MBC_MEMORY_BASE (MBC_MEMORY_BLOCK_INDEX * MBC_MEMORY_BLOCK_SIZE)

static trdc_mbc_memory_block_config_t mbc_memory_block_config = {0};

static void MBC_Init(void)
{
    // Disable SECVIO as a reset source so access violation will not trigger reset.
    // Look at: p. 850-852 of the Security Reference Manual
    ITRC0->OUT_SEL[4][0] = 0xAAAAAAAA;

    TRDC_Init(TRDC);

    // Set control policies for MBC access control configuration registers
    trdc_memory_access_control_config_t memory_access_config = {0};
    memory_access_config.nonsecureUsrX = 1U;
    memory_access_config.nonsecureUsrW = 1U;
    memory_access_config.nonsecureUsrR = 1U;
    memory_access_config.nonsecurePrivX = 1U;
    memory_access_config.nonsecurePrivW = 1U;
    memory_access_config.nonsecurePrivR = 1U;
    memory_access_config.secureUsrX = 1U;
    memory_access_config.secureUsrW = 1U;
    memory_access_config.secureUsrR = 1U;
    memory_access_config.securePrivX = 1U;
    memory_access_config.securePrivW = 1U;
    memory_access_config.securePrivR = 1U;

    TRDC_MbcSetMemoryAccessConfig(TRDC, &memory_access_config, 0U, MBC_ACCESS_CONTROL_POLICY_INDEX);

    // Set the configuration for the MBC slave memory block (Only has one MBC and one domain)
    mbc_memory_block_config.memoryAccessControlSelect = MBC_ACCESS_CONTROL_POLICY_INDEX;
    mbc_memory_block_config.memoryBlockIdx = MBC_MEMORY_BLOCK_INDEX;
    mbc_memory_block_config.slaveMemoryIdx = MBC_SLAVE_INDEX;
    mbc_memory_block_config.nseEnable = false;

    TRDC_MbcSetMemoryBlockConfig(TRDC, &mbc_memory_block_config);
}

static void SetMemoryBlockUnaccessible(void)
{
    // Set to nse enable to disable access in secure mode
    mbc_memory_block_config.nseEnable = true;
    TRDC_MbcSetMemoryBlockConfig(TRDC, &mbc_memory_block_config);
}

static void TouchMemoryBlock(void)
{
    // Touch the memory
    (*(volatile uint32_t *)MBC_MEMORY_BASE);
}

void HardFault_Handler(void)
{
    printf("Resolve access error\r\n");
    mbc_memory_block_config.nseEnable = false; // Set to nse disable to enable access in secure mode
    TRDC_MbcSetMemoryBlockConfig(TRDC, &mbc_memory_block_config);
}

int main(void)
{
    BOARD_InitBootPins();
    BOARD_InitBootClocks();
    BOARD_InitDebugConsole();

    MBC_Init();

    printf("Set the MBC selected memory block not accessible\r\n");
    SetMemoryBlockUnaccessible();

    // Touch the MBC, it will trigger a hard fault
    TouchMemoryBlock();

    printf("Now the MBC selected block is accessible\r\n");
    TouchMemoryBlock();

    TRDC_Deinit(TRDC);

    while (1)
    {
        ;
    }

    return 0;
}
