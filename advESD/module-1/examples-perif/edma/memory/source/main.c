/**
 * @file main.c
 * @author Faroch Mehri (faroch.mehri@yh.se)
 * @brief An example of memory to memory DMA transfer. Look at chapter 16 of the reference manual and
 *        https://mcuxpresso.nxp.com/mcuxsdk/latest/api/devices/MCXN236/index.html#edma-enhanced-direct-memory-access-edma-controller-driver
 *
 * @version 0.1
 * @date 2025-11-24
 *
 * @copyright Copyright (c) 2025
 *
 */
#include <stdio.h>
#include "board.h"
#include <stdlib.h>
#include "pin_mux.h"
#include "fsl_edma.h"
#include "clock_config.h"
#include "fsl_debug_console.h"

#define DMA_CHANNEL 0U
#define BUFLEN (8 * sizeof(uint32_t))

volatile static bool transfer_done = false;

static void callback(edma_handle_t *handle, void *param, bool done, uint32_t tcds)
{
    (void)tcds;
    (void)param;
    (void)handle;

    transfer_done = done;
}

int main(void)
{
    BOARD_InitBootPins();
    BOARD_InitBootClocks();
    BOARD_InitDebugConsole();

    edma_config_t edma_config;
    EDMA_GetDefaultConfig(&edma_config);
    EDMA_Init(DMA0, &edma_config);

    edma_handle_t handle;
    EDMA_CreateHandle(&handle, DMA0, DMA_CHANNEL);
    EDMA_SetCallback(&handle, callback, NULL);

    edma_transfer_config_t xfer;
    uint8_t source[BUFLEN] = {0};
    uint8_t destination[BUFLEN] = {0};

    while (1)
    {
        printf("\r\n     Source: ");
        for (int i = 0; i < BUFLEN; i++)
        {
            source[i] = rand() % 256;
            printf("%02X ", source[i]);
        }
        printf("\r\n");

        transfer_done = false;
        EDMA_PrepareTransfer(&xfer, source, sizeof(uint32_t), destination, sizeof(uint32_t),
                             sizeof(source), sizeof(destination), kEDMA_MemoryToMemory);
        EDMA_SubmitTransfer(&handle, &xfer);
        EDMA_StartTransfer(&handle);

        // Wait on the EDMA to complete the transfer
        while (!transfer_done)
        {
            ;
        }

        printf("Destination: ");
        for (int i = 0; i < BUFLEN; i++)
        {
            printf("%02X ", destination[i]);
        }
        printf("\r\n");

        SDK_DelayAtLeastUs(1000000, SystemCoreClock);
    }

    return 0;
}
