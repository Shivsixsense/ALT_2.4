################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Components/Application/Src/dev_appl.c 

OBJS += \
./Components/Application/Src/dev_appl.o 

C_DEPS += \
./Components/Application/Src/dev_appl.d 


# Each subdirectory must supply rules for building sources it contributes
Components/Application/Src/%.o Components/Application/Src/%.su Components/Application/Src/%.cyclo: ../Components/Application/Src/%.c Components/Application/Src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m0plus -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32G0B1xx '-DCMSIS_device_header=<stm32g0xx.h>' -c -I../Core/Inc -I../Drivers/STM32G0xx_HAL_Driver/Inc -I../Drivers/STM32G0xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32G0xx/Include -I../Drivers/CMSIS/Include -I../Middlewares/Third_Party/FreeRTOS/Source/include -I../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2 -I../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM0 -I"/Users/shiv/Documents/GitHub/ssm-alt-quantum-poc/SSM_ALT_BOUNCE_FW/Components/Application/Inc" -I"/Users/shiv/Documents/GitHub/ssm-alt-quantum-poc/SSM_ALT_BOUNCE_FW/Components/can_tp/inc" -I"/Users/shiv/Documents/GitHub/ssm-alt-quantum-poc/SSM_ALT_BOUNCE_FW/Components/gsm/Inc" -I"/Users/shiv/Documents/GitHub/ssm-alt-quantum-poc/SSM_ALT_BOUNCE_FW/Components/Imu/Inc" -I"/Users/shiv/Documents/GitHub/ssm-alt-quantum-poc/SSM_ALT_BOUNCE_FW/Components/littlefs/Inc" -I"/Users/shiv/Documents/GitHub/ssm-alt-quantum-poc/SSM_ALT_BOUNCE_FW/Components/OTA/inc" -I"/Users/shiv/Documents/GitHub/ssm-alt-quantum-poc/SSM_ALT_BOUNCE_FW/Components/Bounce/inc" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-Components-2f-Application-2f-Src

clean-Components-2f-Application-2f-Src:
	-$(RM) ./Components/Application/Src/dev_appl.cyclo ./Components/Application/Src/dev_appl.d ./Components/Application/Src/dev_appl.o ./Components/Application/Src/dev_appl.su

.PHONY: clean-Components-2f-Application-2f-Src

