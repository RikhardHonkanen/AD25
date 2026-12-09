/**
 * @file main.c
 * @author Faroch Mehri (faroch.mehri@ya.se)
 * @brief An example of using CDOG0. Unlike a WDOG which primarily monitors general program execution flow for malfunctions,
 *        a CDOG is used to detect sophisticated security threats, specifically execution of unauthorized code.
          A CDOG helps protect the integrity of software by detecting unexpected changes (faults)
 *        in code execution flow. It provides two primary mechanisms to detect fault attacks and the execution of unexpected
 *        instruction sequences: A Secure Counter and a Instruction Timer
 *        This mechanisms are parts of the overall secure architecture of the MCXN236, ensuring that the software runs with
 *        integrity and that unauthorized code modifications or bypass attempts are actively stopped.
 *
 *        Look at: https://mcuxpresso.nxp.com/mcuxsdk/latest/api/devices/MCXN236/index.html#cdog
 *                 Chapter 18 of the Security Reference Manual
 *
 * @version 0.1
 * @date 2025-11-08
 *
 * @copyright Copyright (c) 2025
 *
 */
#include <stdio.h>
#include "board.h"
#include "pin_mux.h"
#include "fsl_cdog.h"
#include "clock_config.h"
#include "fsl_debug_console.h"

#define RELOAD USEC_TO_COUNT(1000000, SystemCoreClock)

static volatile secure_counter_t start = 0;

void CDOG0_DriverIRQHandler(void)
{
    NVIC_DisableIRQ(CDOG0_IRQn);

    if (0 != (CDOG0->FLAGS & CDOG_FLAGS_TO_FLAG_MASK))
    {
        printf("CDOG IRQ: Timeout fault occurred\r\n");
    }
    if (0 != (CDOG0->FLAGS & CDOG_FLAGS_MISCOM_FLAG_MASK))
    {
        printf("CDOG IRQ: Miscompare fault occurred\r\n");
    }
    if (0 != (CDOG0->FLAGS & CDOG_FLAGS_SEQ_FLAG_MASK))
    {
        printf("CDOG IRQ: Sequence fault occurred\r\n");
    }
    if (0 != (CDOG0->FLAGS & CDOG_FLAGS_CNT_FLAG_MASK))
    {
        printf("CDOG IRQ: Control fault occurred\r\n");
    }
    if (0 != (CDOG0->FLAGS & CDOG_FLAGS_STATE_FLAG_MASK))
    {
        printf("CDOG IRQ: State fault occurred\r\n");
    }
    if (0 != (CDOG0->FLAGS & CDOG_FLAGS_ADDR_FLAG_MASK))
    {
        printf("CDOG IRQ: Address fault occurred\r\n");
    }
    if (0 != (CDOG0->FLAGS & CDOG_FLAGS_POR_FLAG_MASK))
    {
        printf("CDOG IRQ: POR occurred\r\n");
    }

    CDOG_Stop(CDOG0, start);
    CDOG0->FLAGS = 0x0U; // Clear the flags
    CDOG_Start(CDOG0, RELOAD, start);
    NVIC_EnableIRQ(CDOG0_IRQn);
}

static void secure_func(void)
{
    // Sets start value for secure counter and reload value for instruction timer
    CDOG_Start(CDOG0, RELOAD, start);

    start += 42U;
    CDOG_Add(CDOG0, start); // Add 42 to secure counter

    CDOG_Check(CDOG0, start); // Check if secure counter value is 42

    start -= 2U;
    CDOG_Sub(CDOG0, 2U); // Subtract 2 from secure counter

    CDOG_Check(CDOG0, start); // Check if secure counter value is 40

    start++;
    CDOG_Add1(CDOG0); // Add 1 to secure counter

    CDOG_Stop(CDOG0, start); // Check if secure counter value is 41, and stops CDOG

    start = 100;
    CDOG_Start(CDOG0, RELOAD, start); // Start CDOG again with new secure counter value

    CDOG_Check(CDOG0, start); // Check if secure counter value is 100

    start = 0;
    CDOG_Check(CDOG0, start); // Check if secure counter value is 0, which should trigger FAULT
}

int main(void)
{
    BOARD_InitBootPins();
    BOARD_InitBootClocks();
    BOARD_InitDebugConsole();

    // Set ITRC to reset values.
    // Look at: p. 850-852 of the Security Reference Manual
    ITRC0->OUT_SEL[3][0] = 0xAAAAAAAA;
    ITRC0->OUT_SEL[4][0] = 0xAAAAAAAA;

    cdog_config_t config;
    CDOG_GetDefaultConfig(&config);
    config.timeout = kCDOG_FaultCtrl_EnableInterrupt;
    config.miscompare = kCDOG_FaultCtrl_EnableInterrupt;
    config.sequence = kCDOG_FaultCtrl_EnableInterrupt;
    config.state = kCDOG_FaultCtrl_EnableInterrupt;
    config.address = kCDOG_FaultCtrl_EnableInterrupt;
    config.irq_pause = kCDOG_IrqPauseCtrl_Pause;
    config.debug_halt = kCDOG_DebugHaltCtrl_Pause;
    config.lock = kCDOG_LockCtrl_Unlock;
    assert(kStatus_Success == CDOG_Init(CDOG0, &config));

    secure_func();

    printf("\r\nInstruction timer: %08x\r\n", CDOG0->INSTRUCTION_TIMER);

    SDK_DelayAtLeastUs(1000000, SystemCoreClock);

    // Number of TIMEOUT faults since the last POR(Power-On Reset)
    printf("The number of timeout occurred: %u\r\n\r\n", (CDOG0->STATUS & CDOG_STATUS_NUMTOF_MASK));

    CDOG_Stop(CDOG0, start);

    CDOG_Deinit(CDOG0);

    while (1)
    {
        __WFI();
    }

    return 0;
}
