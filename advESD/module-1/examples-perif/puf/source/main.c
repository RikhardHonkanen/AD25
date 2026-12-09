/**
 * @file main.c
 * @author Faroch Mehri (faroch.mehri@ya.se)
 * @brief An example of the PUF(Physical Unclonable Function). Look at chapter 14 of the SRM and
 *        https://mcuxpresso.nxp.com/mcuxsdk/latest/api/devices/MCXN236/index.html#puf-physical-unclonable-function
 *
 * @version 0.1
 * @date 2025-11-09
 *
 * @copyright Copyright (c) 2025
 *
 */
#include <stdio.h>
#include "board.h"
#include "pin_mux.h"
#include "fsl_puf_v3.h"
#include "clock_config.h"
#include "fsl_debug_console.h"

#undef assert
#define assert(condition)                               \
    do                                                  \
    {                                                   \
        if (!(condition))                               \
        {                                               \
            printf("%d) %s\r\n", __LINE__, #condition); \
            __disable_irq();                            \
            while (1)                                   \
            {                                           \
                __WFI();                                \
            }                                           \
        }                                               \
    } while (0)

#define PUF_NORMAL_QUALITY_SCORE 7   // Look at pages 667 and 668 in the Security Manual Reference
#define PUF_HEADER_VALID 0x95959595U // A magic number used to indicate whether the activationCode is valid and ready for use.

typedef struct
{
    uint32_t header;
    uint32_t unused;
    uint8_t activationCode[PUF_ACTIVATION_CODE_SIZE];
} key_store_t; // Look at page 181

static puf_config_t config;

static void puf_start(void)
{
    uint8_t score = 0;
    key_store_t *key_store = (key_store_t *)FSL_FEATURE_PUF_ACTIVATION_CODE_ADDRESS;

    // Initialize PUF
    PUF_GetDefaultConfig(&config);
    assert(kStatus_Success == PUF_Init(PUF, &config));

    // Run the internal PUF self test
    assert(kStatus_Success == PUF_Test(PUF, &score));
    assert(score <= PUF_NORMAL_QUALITY_SCORE);

    PUF_Deinit(PUF, &config);

    assert(kStatus_Success == PUF_Init(PUF, &config));

    // Check if key store header is valid
    assert(key_store->header == PUF_HEADER_VALID);

    assert(kStatus_Success == PUF_Start(PUF, key_store->activationCode, PUF_ACTIVATION_CODE_SIZE, &score));

    assert(score <= PUF_NORMAL_QUALITY_SCORE);
}

static void puf_stop(void)
{
    puf_key_ctx_t key_ctx;
    SDK_ALIGN(uint8_t buffer[32], 4);

    assert(kStatus_Success == PUF_Stop(PUF));

    // Generate random data operation should be allowed
    assert(kStatus_Success == PUF_GenerateRandom(PUF, buffer, sizeof(buffer)));

    printf("Random Data: ");
    for (size_t i = 0; i < sizeof(buffer); i++)
    {
        printf("%02X ", buffer[i]);
    }
    printf("\r\n");

    // Key operations must be rejected in stopped state
    assert(kStatus_PUF_OperationNotAllowed == PUF_GetKey(PUF, &key_ctx, kPUF_KeyDestRegister, buffer, sizeof(buffer)));

    // Zeroize PUF to erase all volatile PUF-related secrets from hardware memory
    assert(kStatus_Success == PUF_Zeroize(PUF));
    assert(PUF->AR == 0); // Allow register must be set to zero when zeroized

    PUF_Deinit(PUF, &config);
}

static void puf_random_wrap_unwrap(void)
{
    puf_key_ctx_t key_ctx = {0};
    SDK_ALIGN(uint8_t key[32], 4) = {0};
    SDK_ALIGN(uint8_t key_code[PUF_GET_KEY_CODE_SIZE_FOR_KEY_SIZE(sizeof(key))], 4) = {0};

    // PUF_WrapGeneratedRandom generates a random key using the PUF’s secure random number generator
    // and wrap(encrypt) it using a PUF-derived key for secure store or secure use
    key_ctx.keyScopeStarted = kPUF_KeyAllowRegister; // The key can be stored in internal registers
    assert(kStatus_Success == PUF_WrapGeneratedRandom(PUF, &key_ctx, sizeof(key), key_code, sizeof(key_code)));
    assert(kStatus_Success == PUF_Unwrap(PUF, kPUF_KeyDestRegister, key_code, sizeof(key_code), key, sizeof(key)));
    printf("Wrapped Random Key: ");
    for (size_t i = 0; i < sizeof(key_code); i++)
    {
        printf("%02X ", key_code[i]);
    }
    printf("\r\nUnwrapped Random Key: ");
    for (size_t i = 0; i < sizeof(key); i++)
    {
        printf("%02X ", key[i]);
    }
    printf("\r\n\r\n");
}

static void puf_derived_device_key(void)
{
    puf_key_ctx_t key_ctx = {0};
    SDK_ALIGN(uint8_t first_key[32], 4) = {0};
    SDK_ALIGN(uint8_t second_key[32], 4) = {0};

    // Derive first device key
    key_ctx.keyScopeStarted = kPUF_KeyAllowRegister;
    assert(kStatus_Success == PUF_GetKey(PUF, &key_ctx, kPUF_KeyDestRegister, first_key, sizeof(first_key)));

    // Derive second device key
    key_ctx.userCtx1 = 1; // A different context is required. Look at p. 641 and 644
    assert(kStatus_Success == PUF_GetKey(PUF, &key_ctx, kPUF_KeyDestRegister, second_key, sizeof(second_key)));

    assert(0 != memcmp(first_key, second_key, sizeof(first_key)));

    printf(" The First Key: ");
    for (size_t i = 0; i < sizeof(first_key); i++)
    {
        printf("%02X ", first_key[i]);
    }
    printf("\r\nThe Second Key: ");
    for (size_t i = 0; i < sizeof(second_key); i++)
    {
        printf("%02X ", second_key[i]);
    }
    printf("\r\n\r\n");
}

static void puf_user_key_wrap_unwrap(void)
{
    const SDK_ALIGN(uint8_t user_key[], 4) = {0x72, 0x65, 0x68, 0x72, 0x6f, 0x66, 0x6e, 0x6f,
                                              0x6d, 0x6d, 0x6f, 0x63, 0x6e, 0x75, 0x79, 0x72,
                                              0x65, 0x76, 0x73, 0x69, 0x64, 0x72, 0x6f, 0x77,
                                              0x73, 0x73, 0x61, 0x70, 0x73, 0x69, 0x68, 0x54};

    puf_key_ctx_t key_ctx = {0};
    SDK_ALIGN(uint8_t key[sizeof(user_key)], 4);
    SDK_ALIGN(uint8_t key_code[PUF_GET_KEY_CODE_SIZE_FOR_KEY_SIZE(sizeof(user_key))], 4);

    key_ctx.keyScopeStarted = kPUF_KeyAllowRegister;
    assert(kStatus_Success == PUF_Wrap(PUF, &key_ctx, (uint8_t *)user_key, sizeof(user_key), key_code, sizeof(key_code)));
    assert(kStatus_Success == PUF_Unwrap(PUF, kPUF_KeyDestRegister, key_code, sizeof(key_code), key, sizeof(key)));

    // Check if unwrapped key is equal to user_key
    assert(0 == memcmp(key, user_key, sizeof(key)));
}

int main(void)
{
    BOARD_InitBootPins();
    BOARD_InitBootClocks();
    BOARD_InitDebugConsole();

    printf("\r\n---------------- PUF Started ----------------\r\n\r\n");

    puf_start();

    puf_random_wrap_unwrap();

    puf_derived_device_key();

    puf_user_key_wrap_unwrap();

    puf_stop();

    printf("\r\n---------------- PUF Ended ----------------\r\n");

    while (1)
    {
        __WFI();
    }

    return 0;
}
