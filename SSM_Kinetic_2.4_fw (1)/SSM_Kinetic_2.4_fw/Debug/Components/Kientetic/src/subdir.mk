################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Components/Kientetic/src/kienetic.c 

OBJS += \
./Components/Kientetic/src/kienetic.o 

C_DEPS += \
./Components/Kientetic/src/kienetic.d 


# Each subdirectory must supply rules for building sources it contributes
Components/Kientetic/src/%.o Components/Kientetic/src/%.su Components/Kientetic/src/%.cyclo: ../Components/Kientetic/src/%.c Components/Kientetic/src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m0plus -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32G0B1xx '-DCMSIS_device_header=<stm32g0xx.h>' -c -I../Core/Inc -I../Drivers/STM32G0xx_HAL_Driver/Inc -I../Drivers/STM32G0xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32G0xx/Include -I../Drivers/CMSIS/Include -I../Middlewares/Third_Party/FreeRTOS/Source/include -I../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2 -I../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM0 -I"C:/Users/ADMIN/STM32CubeIDE/workspace_1.18.1/SSM_Kinetic_2.4_fw/Components/Application/Inc" -I"C:/Users/ADMIN/STM32CubeIDE/workspace_1.18.1/SSM_Kinetic_2.4_fw/Components/can_tp/inc" -I"C:/Users/ADMIN/STM32CubeIDE/workspace_1.18.1/SSM_Kinetic_2.4_fw/Components/gsm/Inc" -I"C:/Users/ADMIN/STM32CubeIDE/workspace_1.18.1/SSM_Kinetic_2.4_fw/Components/Imu/Inc" -I"C:/Users/ADMIN/STM32CubeIDE/workspace_1.18.1/SSM_Kinetic_2.4_fw/Components/Kientetic/inc" -I"C:/Users/ADMIN/STM32CubeIDE/workspace_1.18.1/SSM_Kinetic_2.4_fw/Components/littlefs/Inc" -I"C:/Users/ADMIN/STM32CubeIDE/workspace_1.18.1/SSM_Kinetic_2.4_fw/Components/OTA/inc" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-Components-2f-Kientetic-2f-src

clean-Components-2f-Kientetic-2f-src:
	-$(RM) ./Components/Kientetic/src/kienetic.cyclo ./Components/Kientetic/src/kienetic.d ./Components/Kientetic/src/kienetic.o ./Components/Kientetic/src/kienetic.su

.PHONY: clean-Components-2f-Kientetic-2f-src

