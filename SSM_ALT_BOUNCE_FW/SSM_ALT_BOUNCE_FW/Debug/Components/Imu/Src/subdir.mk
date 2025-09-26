################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Components/Imu/Src/imu_interface.c 

OBJS += \
./Components/Imu/Src/imu_interface.o 

C_DEPS += \
./Components/Imu/Src/imu_interface.d 


# Each subdirectory must supply rules for building sources it contributes
Components/Imu/Src/%.o Components/Imu/Src/%.su Components/Imu/Src/%.cyclo: ../Components/Imu/Src/%.c Components/Imu/Src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m0plus -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32G0B1xx '-DCMSIS_device_header=<stm32g0xx.h>' -c -I../Core/Inc -I../Drivers/STM32G0xx_HAL_Driver/Inc -I../Drivers/STM32G0xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32G0xx/Include -I../Drivers/CMSIS/Include -I../Middlewares/Third_Party/FreeRTOS/Source/include -I../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2 -I../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM0 -I"/Users/shiv/Documents/GitHub/ssm-alt-quantum-poc/SSM_ALT_BOUNCE_FW/Components/Application/Inc" -I"/Users/shiv/Documents/GitHub/ssm-alt-quantum-poc/SSM_ALT_BOUNCE_FW/Components/can_tp/inc" -I"/Users/shiv/Documents/GitHub/ssm-alt-quantum-poc/SSM_ALT_BOUNCE_FW/Components/gsm/Inc" -I"/Users/shiv/Documents/GitHub/ssm-alt-quantum-poc/SSM_ALT_BOUNCE_FW/Components/Imu/Inc" -I"/Users/shiv/Documents/GitHub/ssm-alt-quantum-poc/SSM_ALT_BOUNCE_FW/Components/littlefs/Inc" -I"/Users/shiv/Documents/GitHub/ssm-alt-quantum-poc/SSM_ALT_BOUNCE_FW/Components/OTA/inc" -I"/Users/shiv/Documents/GitHub/ssm-alt-quantum-poc/SSM_ALT_BOUNCE_FW/Components/Bounce/inc" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-Components-2f-Imu-2f-Src

clean-Components-2f-Imu-2f-Src:
	-$(RM) ./Components/Imu/Src/imu_interface.cyclo ./Components/Imu/Src/imu_interface.d ./Components/Imu/Src/imu_interface.o ./Components/Imu/Src/imu_interface.su

.PHONY: clean-Components-2f-Imu-2f-Src

