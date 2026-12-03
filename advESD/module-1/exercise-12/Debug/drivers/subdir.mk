################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../drivers/fsl_clock.c \
../drivers/fsl_common.c \
../drivers/fsl_common_arm.c \
../drivers/fsl_gpio.c \
../drivers/fsl_lpflexcomm.c \
../drivers/fsl_lpi2c.c \
../drivers/fsl_lpspi.c \
../drivers/fsl_lpuart.c \
../drivers/fsl_reset.c \
../drivers/fsl_spc.c 

C_DEPS += \
./drivers/fsl_clock.d \
./drivers/fsl_common.d \
./drivers/fsl_common_arm.d \
./drivers/fsl_gpio.d \
./drivers/fsl_lpflexcomm.d \
./drivers/fsl_lpi2c.d \
./drivers/fsl_lpspi.d \
./drivers/fsl_lpuart.d \
./drivers/fsl_reset.d \
./drivers/fsl_spc.d 

OBJS += \
./drivers/fsl_clock.o \
./drivers/fsl_common.o \
./drivers/fsl_common_arm.o \
./drivers/fsl_gpio.o \
./drivers/fsl_lpflexcomm.o \
./drivers/fsl_lpi2c.o \
./drivers/fsl_lpspi.o \
./drivers/fsl_lpuart.o \
./drivers/fsl_reset.o \
./drivers/fsl_spc.o 


# Each subdirectory must supply rules for building sources it contributes
drivers/%.o: ../drivers/%.c drivers/subdir.mk
	@echo 'Building file: $<'
	@echo 'Invoking: MCU C Compiler'
	arm-none-eabi-gcc -D__REDLIB__ -DCPU_MCXN236VDF -DCPU_MCXN236VDF_cm33 -DSDK_OS_BAREMETAL -DSDK_DEBUGCONSOLE=1 -DCR_INTEGER_PRINTF -DPRINTF_FLOAT_ENABLE=0 -DSDK_DEBUGCONSOLE_UART -DSERIAL_PORT_TYPE_UART=1 -DSDK_OS_FREE_RTOS -D__MCUXPRESSO -D__USE_CMSIS -DDEBUG -I"/home/rikha/Documents/projects/AD25/advESD/module-1/exercise-12/board" -I"/home/rikha/Documents/projects/AD25/advESD/module-1/exercise-12/source" -I"/home/rikha/Documents/projects/AD25/advESD/module-1/exercise-12/utilities/str" -I"/home/rikha/Documents/projects/AD25/advESD/module-1/exercise-12/drivers" -I"/home/rikha/Documents/projects/AD25/advESD/module-1/exercise-12/component/serial_manager" -I"/home/rikha/Documents/projects/AD25/advESD/module-1/exercise-12/device" -I"/home/rikha/Documents/projects/AD25/advESD/module-1/exercise-12/device/periph1" -I"/home/rikha/Documents/projects/AD25/advESD/module-1/exercise-12/utilities/debug_console" -I"/home/rikha/Documents/projects/AD25/advESD/module-1/exercise-12/CMSIS" -I"/home/rikha/Documents/projects/AD25/advESD/module-1/exercise-12/CMSIS/m-profile" -I"/home/rikha/Documents/projects/AD25/advESD/module-1/exercise-12/component/lists" -I"/home/rikha/Documents/projects/AD25/advESD/module-1/exercise-12/utilities" -I"/home/rikha/Documents/projects/AD25/advESD/module-1/exercise-12/utilities/debug_console/config" -I"/home/rikha/Documents/projects/AD25/advESD/module-1/exercise-12/component/uart" -I"/home/rikha/Documents/projects/AD25/advESD/module-1/exercise-12/freertos/freertos-kernel/portable/GCC/ARM_CM33_NTZ/non_secure" -I"/home/rikha/Documents/projects/AD25/advESD/module-1/exercise-12/freertos/freertos-kernel-upstream/include" -I"/home/rikha/Documents/projects/AD25/advESD/module-1/exercise-12/freertos/freertos-kernel/template" -I"/home/rikha/Documents/projects/AD25/advESD/module-1/exercise-12/freertos/freertos-kernel/template/ARM_CM33_3_priority_bits" -O0 -fno-common -g3 -gdwarf-4 -Wall -c -ffunction-sections -fdata-sections -fno-builtin -fmerge-constants -fmacro-prefix-map="$(<D)/"= -mcpu=cortex-m33 -mfpu=fpv5-sp-d16 -mfloat-abi=hard -mthumb -D__REDLIB__ -fstack-usage -specs=redlib.specs -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@:%.o=%.o)" -MT"$(@:%.o=%.d)" -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '


clean: clean-drivers

clean-drivers:
	-$(RM) ./drivers/fsl_clock.d ./drivers/fsl_clock.o ./drivers/fsl_common.d ./drivers/fsl_common.o ./drivers/fsl_common_arm.d ./drivers/fsl_common_arm.o ./drivers/fsl_gpio.d ./drivers/fsl_gpio.o ./drivers/fsl_lpflexcomm.d ./drivers/fsl_lpflexcomm.o ./drivers/fsl_lpi2c.d ./drivers/fsl_lpi2c.o ./drivers/fsl_lpspi.d ./drivers/fsl_lpspi.o ./drivers/fsl_lpuart.d ./drivers/fsl_lpuart.o ./drivers/fsl_reset.d ./drivers/fsl_reset.o ./drivers/fsl_spc.d ./drivers/fsl_spc.o

.PHONY: clean-drivers

