################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../component/serial_manager/fsl_component_serial_manager.c \
../component/serial_manager/fsl_component_serial_port_uart.c 

C_DEPS += \
./component/serial_manager/fsl_component_serial_manager.d \
./component/serial_manager/fsl_component_serial_port_uart.d 

OBJS += \
./component/serial_manager/fsl_component_serial_manager.o \
./component/serial_manager/fsl_component_serial_port_uart.o 


# Each subdirectory must supply rules for building sources it contributes
component/serial_manager/%.o: ../component/serial_manager/%.c component/serial_manager/subdir.mk
	@echo 'Building file: $<'
	@echo 'Invoking: MCU C Compiler'
	arm-none-eabi-gcc -D__REDLIB__ -DCPU_MCXN236VDF -DCPU_MCXN236VDF_cm33 -DSDK_OS_BAREMETAL -DSDK_DEBUGCONSOLE=1 -DCR_INTEGER_PRINTF -DPRINTF_FLOAT_ENABLE=0 -DSDK_DEBUGCONSOLE_UART -DSERIAL_PORT_TYPE_UART=1 -DSDK_OS_FREE_RTOS -D__MCUXPRESSO -D__USE_CMSIS -DDEBUG -I"/home/rikha/Documents/projects/AD25/advESD/module-1/exercise-12/board" -I"/home/rikha/Documents/projects/AD25/advESD/module-1/exercise-12/source" -I"/home/rikha/Documents/projects/AD25/advESD/module-1/exercise-12/utilities/str" -I"/home/rikha/Documents/projects/AD25/advESD/module-1/exercise-12/drivers" -I"/home/rikha/Documents/projects/AD25/advESD/module-1/exercise-12/component/serial_manager" -I"/home/rikha/Documents/projects/AD25/advESD/module-1/exercise-12/device" -I"/home/rikha/Documents/projects/AD25/advESD/module-1/exercise-12/device/periph1" -I"/home/rikha/Documents/projects/AD25/advESD/module-1/exercise-12/utilities/debug_console" -I"/home/rikha/Documents/projects/AD25/advESD/module-1/exercise-12/CMSIS" -I"/home/rikha/Documents/projects/AD25/advESD/module-1/exercise-12/CMSIS/m-profile" -I"/home/rikha/Documents/projects/AD25/advESD/module-1/exercise-12/component/lists" -I"/home/rikha/Documents/projects/AD25/advESD/module-1/exercise-12/utilities" -I"/home/rikha/Documents/projects/AD25/advESD/module-1/exercise-12/utilities/debug_console/config" -I"/home/rikha/Documents/projects/AD25/advESD/module-1/exercise-12/component/uart" -I"/home/rikha/Documents/projects/AD25/advESD/module-1/exercise-12/freertos/freertos-kernel/portable/GCC/ARM_CM33_NTZ/non_secure" -I"/home/rikha/Documents/projects/AD25/advESD/module-1/exercise-12/freertos/freertos-kernel-upstream/include" -I"/home/rikha/Documents/projects/AD25/advESD/module-1/exercise-12/freertos/freertos-kernel/template" -I"/home/rikha/Documents/projects/AD25/advESD/module-1/exercise-12/freertos/freertos-kernel/template/ARM_CM33_3_priority_bits" -O0 -fno-common -g3 -gdwarf-4 -Wall -c -ffunction-sections -fdata-sections -fno-builtin -fmerge-constants -fmacro-prefix-map="$(<D)/"= -mcpu=cortex-m33 -mfpu=fpv5-sp-d16 -mfloat-abi=hard -mthumb -D__REDLIB__ -fstack-usage -specs=redlib.specs -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@:%.o=%.o)" -MT"$(@:%.o=%.d)" -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '


clean: clean-component-2f-serial_manager

clean-component-2f-serial_manager:
	-$(RM) ./component/serial_manager/fsl_component_serial_manager.d ./component/serial_manager/fsl_component_serial_manager.o ./component/serial_manager/fsl_component_serial_port_uart.d ./component/serial_manager/fsl_component_serial_port_uart.o

.PHONY: clean-component-2f-serial_manager

