/**
 * @file main.c
 * @author Faroch Mehri (faroch.mehri@yh.se)
 * @brief An example of UART EDMA transfer to echo characters.
 *        Look at: https://mcuxpresso.nxp.com/mcuxsdk/latest/api/devices/MCXN236/index.html#lpuart-edma-driver
 *
 * @version 0.1
 * @date 2025-11-24
 *
 * @copyright Copyright (c) 2025
 *
 */
#include <stdio.h>
#include "board.h"
#include "pin_mux.h"
#include "fsl_edma.h"
#include "clock_config.h"
#include "fsl_lpuart_edma.h"
#include "fsl_debug_console.h"

#define LPUART_TX_DMA_CHANNEL 0U
#define LPUART_RX_DMA_CHANNEL 1U

static void callback(LPUART_Type *base, lpuart_edma_handle_t *handle, status_t status, void *)
{
    if (status == kStatus_LPUART_TxIdle)
    {
        LPUART_ReceiveEDMA(base, handle, &(lpuart_transfer_t){.data = (uint8_t *)&LPUART4->DATA, .dataSize = 1});
    }

    if (status == kStatus_LPUART_RxIdle)
    {
        LPUART_SendEDMA(base, handle, &(lpuart_transfer_t){.data = (uint8_t *)&LPUART4->DATA, .dataSize = 1});
    }
}

int main(void)
{
    BOARD_InitBootPins();
    BOARD_InitBootClocks();
    BOARD_InitDebugConsole();

    edma_config_t edma_config;
    EDMA_GetDefaultConfig(&edma_config);
    EDMA_Init(DMA0, &edma_config);

    edma_handle_t tx_handle, rx_handle;
    EDMA_CreateHandle(&tx_handle, DMA0, LPUART_TX_DMA_CHANNEL);
    EDMA_CreateHandle(&rx_handle, DMA0, LPUART_RX_DMA_CHANNEL);

    EDMA_SetChannelMux(DMA0, LPUART_TX_DMA_CHANNEL, kDma0RequestMuxLpFlexcomm4Tx);
    EDMA_SetChannelMux(DMA0, LPUART_RX_DMA_CHANNEL, kDma0RequestMuxLpFlexcomm4Rx);

    // Create LPUART DMA handle
    lpuart_edma_handle_t handle;
    LPUART_TransferCreateHandleEDMA(LPUART4, &handle, callback, NULL, &tx_handle, &rx_handle);

    {
        uint8_t buffer[] = "UART EDMA transfer example\r\n";
        LPUART_SendEDMA(LPUART4, &handle, &(lpuart_transfer_t){.data = buffer, .dataSize = sizeof(buffer) - 1});
    }

    while (1)
    {
        __WFI();
    }

    return 0;
}
