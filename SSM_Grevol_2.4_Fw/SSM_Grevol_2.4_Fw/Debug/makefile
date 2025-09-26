################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

-include ../makefile.init

RM := rm -rf

# All of the sources participating in the build are defined here
-include sources.mk
-include Middlewares/Third_Party/FreeRTOS/Source/portable/MemMang/subdir.mk
-include Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM0/subdir.mk
-include Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2/subdir.mk
-include Middlewares/Third_Party/FreeRTOS/Source/subdir.mk
-include Drivers/STM32G0xx_HAL_Driver/Src/subdir.mk
-include Core/Startup/subdir.mk
-include Core/Src/subdir.mk
-include Components/littlefs/Src/subdir.mk
-include Components/gsm/Src/subdir.mk
-include Components/flash/src/subdir.mk
-include Components/can_tp/src/subdir.mk
-include Components/OTA/src/subdir.mk
-include Components/Imu/Src/subdir.mk
-include Components/Grevol/src/subdir.mk
-include Components/Application/Src/subdir.mk
-include objects.mk

ifneq ($(MAKECMDGOALS),clean)
ifneq ($(strip $(S_DEPS)),)
-include $(S_DEPS)
endif
ifneq ($(strip $(S_UPPER_DEPS)),)
-include $(S_UPPER_DEPS)
endif
ifneq ($(strip $(C_DEPS)),)
-include $(C_DEPS)
endif
endif

-include ../makefile.defs

OPTIONAL_TOOL_DEPS := \
$(wildcard ../makefile.defs) \
$(wildcard ../makefile.init) \
$(wildcard ../makefile.targets) \


BUILD_ARTIFACT_NAME := SSM_Grevol_2.4_Fw
BUILD_ARTIFACT_EXTENSION := elf
BUILD_ARTIFACT_PREFIX :=
BUILD_ARTIFACT := $(BUILD_ARTIFACT_PREFIX)$(BUILD_ARTIFACT_NAME)$(if $(BUILD_ARTIFACT_EXTENSION),.$(BUILD_ARTIFACT_EXTENSION),)

# Add inputs and outputs from these tool invocations to the build variables 
EXECUTABLES += \
SSM_Grevol_2.4_Fw.elf \

MAP_FILES += \
SSM_Grevol_2.4_Fw.map \

SIZE_OUTPUT += \
default.size.stdout \

OBJDUMP_LIST += \
SSM_Grevol_2.4_Fw.list \

OBJCOPY_SREC += \
SSM_Grevol_2.4_Fw.srec \


# All Target
all: main-build

# Main-build Target
main-build: SSM_Grevol_2.4_Fw.elf secondary-outputs

# Tool invocations
SSM_Grevol_2.4_Fw.elf SSM_Grevol_2.4_Fw.map: $(OBJS) $(USER_OBJS) /Users/shiv/STM32CubeIDE/workspace_1.16.1/SSM_Grevol_2.4_Fw/STM32G0B1CETX_FLASH.ld makefile objects.list $(OPTIONAL_TOOL_DEPS)
	arm-none-eabi-gcc -o "SSM_Grevol_2.4_Fw.elf" @"objects.list" $(USER_OBJS) $(LIBS) -mcpu=cortex-m0plus -T"/Users/shiv/STM32CubeIDE/workspace_1.16.1/SSM_Grevol_2.4_Fw/STM32G0B1CETX_FLASH.ld" --specs=nosys.specs -Wl,-Map="SSM_Grevol_2.4_Fw.map" -Wl,--gc-sections -static --specs=nano.specs -mfloat-abi=soft -mthumb -u _printf_float -u _scanf_float -Wl,--start-group -lc -lm -Wl,--end-group
	@echo 'Finished building target: $@'
	@echo ' '

default.size.stdout: $(EXECUTABLES) makefile objects.list $(OPTIONAL_TOOL_DEPS)
	arm-none-eabi-size  $(EXECUTABLES)
	@echo 'Finished building: $@'
	@echo ' '

SSM_Grevol_2.4_Fw.list: $(EXECUTABLES) makefile objects.list $(OPTIONAL_TOOL_DEPS)
	arm-none-eabi-objdump -h -S $(EXECUTABLES) > "SSM_Grevol_2.4_Fw.list"
	@echo 'Finished building: $@'
	@echo ' '

SSM_Grevol_2.4_Fw.srec: $(EXECUTABLES) makefile objects.list $(OPTIONAL_TOOL_DEPS)
	arm-none-eabi-objcopy  -O srec $(EXECUTABLES) "SSM_Grevol_2.4_Fw.srec"
	@echo 'Finished building: $@'
	@echo ' '

# Other Targets
clean:
	-$(RM) SSM_Grevol_2.4_Fw.elf SSM_Grevol_2.4_Fw.list SSM_Grevol_2.4_Fw.map SSM_Grevol_2.4_Fw.srec default.size.stdout
	-@echo ' '

secondary-outputs: $(SIZE_OUTPUT) $(OBJDUMP_LIST) $(OBJCOPY_SREC)

fail-specified-linker-script-missing:
	@echo 'Error: Cannot find the specified linker script. Check the linker settings in the build configuration.'
	@exit 2

warn-no-linker-script-specified:
	@echo 'Warning: No linker script specified. Check the linker settings in the build configuration.'

.PHONY: all clean dependents main-build fail-specified-linker-script-missing warn-no-linker-script-specified

-include ../makefile.targets
