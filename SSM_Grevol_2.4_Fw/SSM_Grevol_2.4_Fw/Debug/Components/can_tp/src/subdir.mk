################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Components/can_tp/src/can_interface.c 

OBJS += \
./Components/can_tp/src/can_interface.o 

C_DEPS += \
./Components/can_tp/src/can_interface.d 


# Each subdirectory must supply rules for building sources it contributes
Components/can_tp/src/%.o Components/can_tp/src/%.su Components/can_tp/src/%.cyclo: ../Components/can_tp/src/%.c Components/can_tp/src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m0plus -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32G0B1xx '-DCMSIS_device_header=<stm32g0xx.h>' -c -I../Core/Inc -I../Drivers/STM32G0xx_HAL_Driver/Inc -I../Drivers/STM32G0xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32G0xx/Include -I../Drivers/CMSIS/Include -I../Middlewares/Third_Party/FreeRTOS/Source/include -I../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2 -I../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM0 -I"/Users/shiv/STM32CubeIDE/workspace_1.16.1/SSM_Grevol_2.4_Fw/Components/Application/Inc" -I"/Users/shiv/STM32CubeIDE/workspace_1.16.1/SSM_Grevol_2.4_Fw/Components/can_tp/inc" -I"/Users/shiv/STM32CubeIDE/workspace_1.16.1/SSM_Grevol_2.4_Fw/Components/flash/inc" -I"/Users/shiv/STM32CubeIDE/workspace_1.16.1/SSM_Grevol_2.4_Fw/Components/Grevol/inc" -I"/Users/shiv/STM32CubeIDE/workspace_1.16.1/SSM_Grevol_2.4_Fw/Components/gsm/Inc" -I"/Users/shiv/STM32CubeIDE/workspace_1.16.1/SSM_Grevol_2.4_Fw/Components/Imu/Inc" -I"/Users/shiv/STM32CubeIDE/workspace_1.16.1/SSM_Grevol_2.4_Fw/Components/littlefs/Inc" -I"/Users/shiv/STM32CubeIDE/workspace_1.16.1/SSM_Grevol_2.4_Fw/Components/OTA/inc" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-Components-2f-can_tp-2f-src

clean-Components-2f-can_tp-2f-src:
	-$(RM) ./Components/can_tp/src/can_interface.cyclo ./Components/can_tp/src/can_interface.d ./Components/can_tp/src/can_interface.o ./Components/can_tp/src/can_interface.su

.PHONY: clean-Components-2f-can_tp-2f-src

