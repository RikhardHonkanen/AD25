/**
 * @file main.c
 * @author Faroch Mehri (faroch.mehri@yh.se)
 * @brief An example of peripheral to memory and memory to peripheral DMA transfer. Look at chapter 16 of the reference manual and
 *        https://mcuxpresso.nxp.com/mcuxsdk/latest/api/devices/MCXN236/index.html#edma-enhanced-direct-memory-access-edma-controller-driver
 *		  https://mcuxpresso.nxp.com/mcuxsdk/latest/api/devices/MCXN236/index.html#lpadc-12-bit-sar-analog-to-digital-converter-driver
 *		  https://mcuxpresso.nxp.com/mcuxsdk/latest/api/devices/MCXN236/index.html#lpuart-edma-driver
 *
 * 	      Connect TMP36 to the following pins:
 *           Vs --> VDDA
 *           GND --> GND
 *           Vout --> P4_6 (J4 pin 2)
 *
 * @version 0.1
 * @date 2025-11-24
 *
 * @copyright Copyright (c) 2025
 *
 */
#include <stdio.h>
#include "board.h"
#include <assert.h>
#include "pin_mux.h"
#include "fsl_spc.h"
#include "fsl_edma.h"
#include "fsl_lptmr.h"
#include "fsl_lpadc.h"
#include "fsl_lpuart.h"
#include "fsl_inputmux.h"
#include "clock_config.h"
#include "fsl_lpuart_edma.h"
#include "fsl_debug_console.h"

#define DMA_ADC_CHANNEL 0U
#define DMA_UART_TX_CHANNEL 1U

#define ADC_CHANNEL 3U    // The ADC channel is ADC0_A3 which is connected to P4_6(J4:2)
#define ADC_COMMAND_ID 1U // The command ID
#define ADC_TRIGGER_ID 0U // The trigger ID
#define ADC_RESOLUTION 16U
#define ADC_VOLTAGE_REFERENCE 3300.0f // The reference voltage in millivolts

#define TMP36_OFFSET 500    // The sensor offset
#define TMP36_MV_CELSIUS 10 // Every 10 mv is a celcius degree

static uint32_t sample;
static lpuart_edma_handle_t uart_handle;

void EDMA_0_CH0_IRQHandler(void)
{
    if (0 != (EDMA_GetChannelStatusFlags(DMA0, DMA_ADC_CHANNEL) & kEDMA_InterruptFlag))
    {
        EDMA_ClearChannelStatusFlags(DMA0, DMA_ADC_CHANNEL, kEDMA_InterruptFlag);

        char buffer[32] = {0};
        float millivolts = (sample & ADC_RESFIFO_D_MASK) * (ADC_VOLTAGE_REFERENCE / ((1 << ADC_RESOLUTION) - 1));
        sprintf(buffer, "\r\nTemperature: %.2f °C", (millivolts - TMP36_OFFSET) / TMP36_MV_CELSIUS);

        LPUART_SendEDMA(LPUART4, &uart_handle, &(lpuart_transfer_t){.data = (uint8_t *)buffer, .dataSize = strlen(buffer)});

        EDMA_EnableChannelRequest(DMA0, DMA_ADC_CHANNEL);
    }
}

static void ADC_Init(void)
{
    // Attach FRO HF to ADC0
    CLOCK_SetClkDiv(kCLOCK_DivAdc0Clk, 1U);
    CLOCK_AttachClk(kFRO12M_to_ADC0);

    // Enable VREF in active mode
    SPC_EnableActiveModeAnalogModules(SPC0, kSPC_controlVref);

    lpadc_config_t adc_config;
    lpadc_conv_trigger_config_t trigger_config;
    lpadc_conv_command_config_t command_config;

    LPADC_GetDefaultConfig(&adc_config);
    adc_config.enableAnalogPreliminary = true;
    adc_config.powerLevelMode = kLPADC_PowerLevelAlt4;
    adc_config.referenceVoltageSource = kLPADC_ReferenceVoltageAlt3; // Use VREF as the reference voltage
    adc_config.conversionAverageMode = kLPADC_ConversionAverage128;
    adc_config.enableInDozeMode = true;
    LPADC_Init(ADC0, &adc_config);

    // Do offset calibration (offsets for channels A and B)
    assert(kStatus_Success == LPADC_DoOffsetCalibration(ADC0));

    // Do auto calibration
    LPADC_DoAutoCalibration(ADC0);

    // Configure the conversion command slot which can be triggered.
    // A conversion command defines how the ADC should sample and convert an analog input.
    // Each command independently makes a channel and conversion type selection.
    LPADC_GetDefaultConvCommandConfig(&command_config);
    command_config.channelNumber = ADC_CHANNEL;
    command_config.conversionResolutionMode = kLPADC_ConversionResolutionHigh;
    LPADC_SetConvCommandConfig(ADC0, ADC_COMMAND_ID, &command_config);

    // Set trigger configuration. There are 4 trigger sources
    // Each trigger can be software or hardware generated
    LPADC_GetDefaultConvTriggerConfig(&trigger_config);
    trigger_config.targetCommandId = ADC_COMMAND_ID;
    trigger_config.enableHardwareTrigger = true;
    LPADC_SetConvTriggerConfig(ADC0, ADC_TRIGGER_ID, &trigger_config);

    LPADC_EnableFIFO0WatermarkDMA(ADC0, true);
}

static void DMA_Init(void)
{
    edma_config_t dma_config;
    EDMA_GetDefaultConfig(&dma_config);
    EDMA_Init(DMA0, &dma_config);

    static edma_handle_t handle;
    EDMA_CreateHandle(&handle, DMA0, DMA_UART_TX_CHANNEL);
    EDMA_SetChannelMux(DMA0, DMA_UART_TX_CHANNEL, kDma0RequestMuxLpFlexcomm4Tx);
    LPUART_TransferCreateHandleEDMA(LPUART4, &uart_handle, NULL, NULL, &handle, NULL);

    edma_transfer_config_t dma_transfer_config;
    EDMA_PrepareTransfer(&dma_transfer_config, (void *)&ADC0->RESFIFO[0], sizeof(uint32_t),
                         (void *)&sample, sizeof(sample), sizeof(sample), sizeof(sample),
                         kEDMA_PeripheralToMemory);

    // Used to change the destination address to the original value
    dma_transfer_config.dstMajorLoopOffset = -(int32_t)sizeof(sample);

    EDMA_SetChannelMux(DMA0, DMA_ADC_CHANNEL, kDma0RequestMuxAdc0FifoARequest);
    EDMA_SetTransferConfig(DMA0, DMA_ADC_CHANNEL, &dma_transfer_config, NULL);

    EDMA_EnableChannelInterrupts(DMA0, DMA_ADC_CHANNEL, kEDMA_MajorInterruptEnable);
    NVIC_EnableIRQ(EDMA_0_CH0_IRQn);

    // Enable clock of the INPUTMUX
    CLOCK_EnableClock(kCLOCK_InputMux0);

    // Connect ADC FIFO flag to the DMA Channel trigger
    INPUTMUX_EnableSignal(INPUTMUX0, kINPUTMUX_Adc0FifoARequestToDma0Ch21Ena, true);

    EDMA_EnableChannelRequest(DMA0, DMA_ADC_CHANNEL);
}

static void TMR_Start(void)
{
    CLOCK_SetupClockCtrl(kCLOCK_FRO12MHZ_ENA);

    lptmr_config_t config;
    LPTMR_GetDefaultConfig(&config);
    config.prescalerClockSource = kLPTMR_PrescalerClock_0;
    LPTMR_Init(LPTMR0, &config);

    LPTMR_SetTimerPeriod(LPTMR0, MSEC_TO_COUNT(500U, CLOCK_GetFreq(kCLOCK_Fro12M)));

    // Connect LPTMR trigger output to ADC trigger input
    INPUTMUX_AttachSignal(INPUTMUX0, 0U, kINPUTMUX_Lptmr0ToAdc0Trigger);

    LPTMR_StartTimer(LPTMR0);
}

int main(void)
{
    BOARD_InitBootPins();
    BOARD_InitBootClocks();
    BOARD_InitDebugConsole();

    ADC_Init(); // Initialize the LPADC

    DMA_Init(); // Initialize the EDMA

    TMR_Start(); // Initialize and start the LPTMR

    while (1)
    {
        __WFI();
    }

    return 0;
}
