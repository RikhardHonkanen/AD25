#include <stdio.h>
#include "board.h"
#include "pin_mux.h"
#include "mcuxClEls.h"
#include "peripherals.h"
#include "clock_config.h"
#include "mcuxClToolchain.h"
#include "fsl_debug_console.h"
#include "mcuxCsslFlowProtection.h"
#include "mcuxClCore_FunctionIdentifiers.h"

#undef assert
#define assert(condition) do {\
			if(!(condition)) {\
				printf("%d) %s\r\n", __LINE__, #condition); \
				__disable_irq(); \
				while(1) { __WFI(); } \
			}\
		} while(0)

static ALIGNED uint8_t aes_key[MCUXCLELS_CIPHER_KEY_SIZE_AES_256];
static ALIGNED uint8_t aes_iv[MCUXCLELS_CIPHER_BLOCK_SIZE_AES];
static ALIGNED uint8_t cipher[MCUXCLELS_CIPHER_BLOCK_SIZE_AES];
static ALIGNED uint8_t output[MCUXCLELS_CIPHER_BLOCK_SIZE_AES];
static ALIGNED uint8_t input[MCUXCLELS_CIPHER_BLOCK_SIZE_AES];

static inline void mcuxCl_Els_Init(mcuxClEls_ResetOption_t options)
{
	// Enable the ELS.
    MCUX_CSSL_FP_FUNCTION_CALL_BEGIN(result, token, mcuxClEls_Enable_Async());
    // mcuxClEls_Enable_Async is a flow-protected function: Check the protection token and the return value
    assert((MCUX_CSSL_FP_FUNCTION_CALLED(mcuxClEls_Enable_Async) == token) && (MCUXCLELS_STATUS_OK_WAIT == result));
    MCUX_CSSL_FP_FUNCTION_CALL_END();

    // Wait for the mcuxClEls_Enable_Async operation to complete.
    MCUX_CSSL_FP_FUNCTION_CALL_BEGIN(result, token, mcuxClEls_WaitForOperation(MCUXCLELS_ERROR_FLAGS_CLEAR));
    // mcuxClEls_WaitForOperation is a flow-protected function: Check the protection token and the return value
    assert((MCUX_CSSL_FP_FUNCTION_CALLED(mcuxClEls_WaitForOperation) == token) && (MCUXCLELS_STATUS_OK == result));
    MCUX_CSSL_FP_FUNCTION_CALL_END();

    // Reset ELS
    MCUX_CSSL_FP_FUNCTION_CALL_BEGIN(result, token, mcuxClEls_Reset_Async(options));
    // mcuxClEls_Reset_Async is a flow-protected function: Check the protection token and the return value
    assert((MCUX_CSSL_FP_FUNCTION_CALLED(mcuxClEls_Reset_Async) == token) && (MCUXCLELS_STATUS_OK_WAIT == result));
    MCUX_CSSL_FP_FUNCTION_CALL_END();

    // Wait for the mcuxClEls_Reset_Async operation to complete.
    MCUX_CSSL_FP_FUNCTION_CALL_BEGIN(result, token, mcuxClEls_WaitForOperation(MCUXCLELS_ERROR_FLAGS_CLEAR));
    // mcuxClEls_WaitForOperation is a flow-protected function: Check the protection token and the return value
    assert((MCUX_CSSL_FP_FUNCTION_CALLED(mcuxClEls_WaitForOperation) == token) && (MCUXCLELS_STATUS_OK == result));
    MCUX_CSSL_FP_FUNCTION_CALL_END();
}

static inline void mcuxCl_Els_Disable(void)
{
	// Disable the ELS.
    MCUX_CSSL_FP_FUNCTION_CALL_BEGIN(result, token, mcuxClEls_Disable());
    // mcuxClEls_Disable is a flow-protected function: Check the protection token and the return value
    assert((MCUX_CSSL_FP_FUNCTION_CALLED(mcuxClEls_Disable) == token) && (MCUXCLELS_STATUS_OK == result));
    MCUX_CSSL_FP_FUNCTION_CALL_END();
}

static void mcuxClEls_Cipher_Aes_Cbc_Encrypt(void)
{
    // Initialize ELS, Enable the ELS
	mcuxCl_Els_Init(MCUXCLELS_RESET_DO_NOT_CANCEL);

    mcuxClEls_CipherOption_t cipher_options = {0U};                        // Initialize a new configuration for the planned mcuxClEls_Cipher_Async operation.
    cipher_options.bits.cphmde = MCUXCLELS_CIPHERPARAM_ALGORITHM_AES_CBC;  // Configure the AES block cipher mode of operation to be the CBC (Cipher Block Chaining) mode.
    cipher_options.bits.dcrpt = MCUXCLELS_CIPHER_ENCRYPT;                  // Configure that the mcuxClEls_Cipher_Async operation shall perform  encryption.
    cipher_options.bits.extkey = MCUXCLELS_CIPHER_EXTERNAL_KEY;            // Configure that an external key should be used.

    // Perform the encryption.
    MCUX_CSSL_FP_FUNCTION_CALL_BEGIN(result, token, mcuxClEls_Cipher_Async(
            cipher_options,                            // Set the prepared configuration.
            (mcuxClEls_KeyIndex_t)0U,                  // This parameter (keyIdx) is ignored, since an external key is used.
            (const uint8_t *)aes_key, sizeof(aes_key), // The AES key for the encryption (external key).
            input, sizeof(input),                      // The plaintext to encrypt. Note that this plaintext's length is a multiple of the block length, so no padding is required.
			aes_iv,                                    // The IV (Initialization Vector) used for the encryption.
            cipher                                     // Output buffer, which the operation will write the ciphertext to.
        )
    );
    // mcuxClEls_Cipher_Async is a flow-protected function: Check the protection token and the return value
    assert((MCUX_CSSL_FP_FUNCTION_CALLED(mcuxClEls_Cipher_Async) == token) && (MCUXCLELS_STATUS_OK_WAIT == result));
    MCUX_CSSL_FP_FUNCTION_CALL_END();

    // Wait for the mcuxClEls_Cipher_Async operation to complete.
    MCUX_CSSL_FP_FUNCTION_CALL_BEGIN(result, token, mcuxClEls_WaitForOperation(MCUXCLELS_ERROR_FLAGS_CLEAR));
    // mcuxClEls_WaitForOperation is a flow-protected function: Check the protection token and the return value
    assert((MCUX_CSSL_FP_FUNCTION_CALLED(mcuxClEls_WaitForOperation) == token) && (MCUXCLELS_STATUS_OK == result));
    MCUX_CSSL_FP_FUNCTION_CALL_END();

    // Disable the ELS
    mcuxCl_Els_Disable();
}

static void mcuxClEls_Cipher_Aes_Cbc_Decrypt(void)
{
    // Initialize ELS, Enable the ELS
	mcuxCl_Els_Init(MCUXCLELS_RESET_DO_NOT_CANCEL);

    mcuxClEls_CipherOption_t cipher_options = {0U};                        // Initialize a new configuration for the planned mcuxClEls_Cipher_Async operation.
    cipher_options.bits.cphmde = MCUXCLELS_CIPHERPARAM_ALGORITHM_AES_CBC;  // Configure the AES block cipher mode of operation to be the CBC (Cipher Block Chaining) mode.
    cipher_options.bits.dcrpt = MCUXCLELS_CIPHER_DECRYPT;                  // Configure that the mcuxClEls_Cipher_Async operation shall perform  encryption.
    cipher_options.bits.extkey = MCUXCLELS_CIPHER_EXTERNAL_KEY;            // Configure that an external key should be used.

    // Perform the decryption.
    MCUX_CSSL_FP_FUNCTION_CALL_BEGIN(result, token, mcuxClEls_Cipher_Async(
            cipher_options,                            // Set the prepared configuration.
            (mcuxClEls_KeyIndex_t)0U,                  // This parameter (keyIdx) is ignored, since an external key is used.
            (const uint8_t *)aes_key, sizeof(aes_key), // The AES key for the encryption (external key).
            cipher, sizeof(cipher),                    // The cipher to decrypt. Note that this plaintext's length is a multiple of the block length.
            aes_iv,                                    // The IV (Initialization Vector) used for the encryption.
            output                                     // Output buffer, which the operation will write the plaintext to.
         )
    );
    // mcuxClEls_Cipher_Async is a flow-protected function: Check the protection token and the return value
    assert((MCUX_CSSL_FP_FUNCTION_CALLED(mcuxClEls_Cipher_Async) == token) && (MCUXCLELS_STATUS_OK_WAIT == result));
    MCUX_CSSL_FP_FUNCTION_CALL_END();

    // Wait for the mcuxClEls_Cipher_Async operation to complete.
    MCUX_CSSL_FP_FUNCTION_CALL_BEGIN(result, token, mcuxClEls_WaitForOperation(MCUXCLELS_ERROR_FLAGS_CLEAR));
    // mcuxClEls_WaitForOperation is a flow-protected function: Check the protection token and the return value
    assert((MCUX_CSSL_FP_FUNCTION_CALLED(mcuxClEls_WaitForOperation) == token) && (MCUXCLELS_STATUS_OK == result));
    MCUX_CSSL_FP_FUNCTION_CALL_END();

    // Disable the ELS
    mcuxCl_Els_Disable();
}

static inline void mcuxCl_Els_KeyDelete(mcuxClEls_KeyIndex_t keyIdx)
{
    MCUX_CSSL_FP_FUNCTION_CALL_BEGIN(result, token, mcuxClEls_KeyDelete_Async(keyIdx));
    // mcuxClEls_KeyDelete_Async is a flow-protected function: Check the protection token and the return value
    assert((MCUX_CSSL_FP_FUNCTION_CALLED(mcuxClEls_KeyDelete_Async) == token) && (MCUXCLELS_STATUS_OK_WAIT == result));
    MCUX_CSSL_FP_FUNCTION_CALL_END();

    // Wait for the mcuxClEls_KeyDelete_Async operation to complete.
    MCUX_CSSL_FP_FUNCTION_CALL_BEGIN(result, token, mcuxClEls_WaitForOperation(MCUXCLELS_ERROR_FLAGS_CLEAR));
    // mcuxClEls_WaitForOperation is a flow-protected function: Check the protection token and the return value
    assert((MCUX_CSSL_FP_FUNCTION_CALLED(mcuxClEls_WaitForOperation) == token) && (MCUXCLELS_STATUS_OK == result));
    MCUX_CSSL_FP_FUNCTION_CALL_END();
}

static void mcuxClEls_Get_Random(uint8_t *buffer, size_t size)
{
    // Initialize ELS, Enable the ELS
	mcuxCl_Els_Init(MCUXCLELS_RESET_DO_NOT_CANCEL);

    // PRNG needs to be initialized; this can be done by calling mcuxClEls_KeyDelete_Async
	// to delete any key slot which can even be empty. Deleted keySlot 18
	mcuxCl_Els_KeyDelete(18);

    // fill the buffer with random numbers from PRNG.
    MCUX_CSSL_FP_FUNCTION_CALL_BEGIN(result, token, mcuxClEls_Prng_GetRandom(buffer, size));
    // mcuxClEls_Prng_GetRandom is a flow-protected function: Check the protection token and the return value
    assert((MCUX_CSSL_FP_FUNCTION_CALLED(mcuxClEls_Prng_GetRandom) == token) && (MCUXCLELS_STATUS_OK == result));
    MCUX_CSSL_FP_FUNCTION_CALL_END();

    // Disable the ELS
    mcuxCl_Els_Disable();
}

int main(void)
{
    BOARD_InitBootPins();
    BOARD_InitBootClocks();
    BOARD_InitDebugConsole();
    BOARD_InitBootPeripherals();

    mcuxClEls_Get_Random(aes_key, sizeof(aes_key));

	printf("\r\nAES Key: ");
	for(int i = 0; i < sizeof(aes_key); i++)
	{
		printf("%02X ", aes_key[i]);
	}
	printf("\r\n");

    while(1)
    {
    	SDK_DelayAtLeastUs(1000000, SystemCoreClock);

    	mcuxClEls_Get_Random(aes_iv, sizeof(aes_iv));

    	mcuxClEls_Get_Random(input, sizeof(input));
		printf("\r\n Input: ");
    	for(int i = 0; i < sizeof(input); i++)
    	{
    		printf("%02X ", input[i]);
    	}
    	printf("\r\n");

		mcuxClEls_Cipher_Aes_Cbc_Encrypt();

		printf("Cipher: ");
    	for(int i = 0; i < sizeof(cipher); i++)
    	{
    		printf("%02X ", cipher[i]);
    	}
    	printf("\r\n");

		mcuxClEls_Cipher_Aes_Cbc_Decrypt();

		printf("Output: ");
    	for(int i = 0; i < sizeof(output); i++)
    	{
    		printf("%02X ", output[i]);
    	}
    	printf("\r\n");

        if(0 != memcmp(input, output, sizeof(input)))
        {
        	printf("input != output\r\n");
        }
    }

    return 0 ;
}
