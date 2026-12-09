/**
 * @file main.c
 * @author Faroch Mehri (faroch.mehri@ya.se)
 * @brief An example of using the CRC module. Look at chapter 31 in the Reference Manual and
 *                 https://mcuxpresso.nxp.com/mcuxsdk/latest/api/devices/MCXN236/index.html#crc-cyclic-redundancy-check-driver
 *
 * @version 0.1
 * @date 2025-11-08
 *
 * @copyright Copyright (c) 2025
 *
 */
#include <stdio.h>
#include "board.h"
#include <limits.h>
#include "pin_mux.h"
#include "fsl_crc.h"
#include "clock_config.h"
#include "fsl_debug_console.h"

static uint16_t get_crc16(const uint8_t *buf, size_t len)
{
    uint16_t crc;
    static const crc_config_t config = {
        .crcResult = kCrcFinalChecksum,
        .polynomial = 0x8005U, // x^16 + x^15 + x^2 + x^0 (x^16 omitted)
        .crcBits = kCrcBits16,
        .reflectOut = true,
        .reflectIn = true};

    CRC_Init(CRC0, &config);

    CRC_WriteData(CRC0, buf, len);

    crc = CRC_Get16bitResult(CRC0);

    CRC_Deinit(CRC0);

    return crc;
}

int main(void)
{
    BOARD_InitBootPins();
    BOARD_InitBootClocks();
    BOARD_InitDebugConsole();

    uint8_t data[] = {'H', 'e', 'l', 'l', 'o', ' ', 'W', 'o', 'r', 'l', 'd', '!', 0, 0};

    uint16_t crc = get_crc16(data, sizeof(data) - 2);
    (void)printf("The CRC-16 of the data: 0x%04X\r\n", crc);

    // Checksum the message
    data[sizeof(data) - 2] = (crc & UCHAR_MAX);
    data[sizeof(data) - 1] = ((crc >> CHAR_BIT) & UCHAR_MAX);

    crc = get_crc16(data, sizeof(data));
    (void)printf("%s) The CRC is 0x%04X\r\n", (crc == 0) ? " OKAY" : "ERROR", crc);

    data[0] = 'h'; // Change the data

    crc = get_crc16(data, sizeof(data));
    (void)printf("%s) The CRC is 0x%04X\r\n", (crc == 0) ? " OKAY" : "ERROR", crc);

    while (1)
    {
        __WFI();
    }

    return 0;
}
