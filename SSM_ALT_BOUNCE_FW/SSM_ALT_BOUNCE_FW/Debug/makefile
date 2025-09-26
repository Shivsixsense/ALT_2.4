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
-include Components/can_tp/src/subdir.mk
-include Components/OTA/src/subdir.mk
-include Components/Imu/Src/subdir.mk
-include Components/Bounce/src/subdir.mk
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


BUILD_ARTIFACT_NAME := SSM_ALT_BOUNCE_FW
BUILD_ARTIFACT_EXTENSION := elf
BUILD_ARTIFACT_PREFIX :=
BUILD_ARTIFACT := $(BUILD_ARTIFACT_PREFIX)$(BUILD_ARTIFACT_NAME)$(if $(BUILD_ARTIFACT_EXTENSION),.$(BUILD_ARTIFACT_EXTENSION),)

# Add inputs and outputs from these tool invocations to the build variables 
EXECUTABLES += \
SSM_ALT_BOUNCE_FW.elf \

MAP_FILES += \
SSM_ALT_BOUNCE_FW.map \

SIZE_OUTPUT += \
default.size.stdout \

OBJDUMP_LIST += \
SSM_ALT_BOUNCE_FW.list \

OBJCOPY_HEX += \
SSM_ALT_BOUNCE_FW.hex \

OBJCOPY_SREC += \
SSM_ALT_BOUNCE_FW.srec \


# All Target
all: main-build

# Main-build Target
main-build: SSM_ALT_BOUNCE_FW.elf secondary-outputs

# Tool invocations
SSM_ALT_BOUNCE_FW.elf SSM_ALT_BOUNCE_FW.map: $(OBJS) $(USER_OBJS) /Users/shiv/Documents/GitHub/ssm-alt-quantum-poc/SSM_ALT_BOUNCE_FW/STM32G0B1CETX_FLASH.ld makefile objects.list $(OPTIONAL_TOOL_DEPS)
	arm-none-eabi-gcc -o "SSM_ALT_BOUNCE_FW.elf" @"objects.list" $(USER_OBJS) $(LIBS) -mcpu=cortex-m0plus -T"/Users/shiv/Documents/GitHub/ssm-alt-quantum-poc/SSM_ALT_BOUNCE_FW/STM32G0B1CETX_FLASH.ld" --specs=nosys.specs -Wl,-Map="SSM_ALT_BOUNCE_FW.map" -Wl,--gc-sections -static --specs=nano.specs -mfloat-abi=soft -mthumb -u _printf_float -u _scanf_float -Wl,--start-group -lc -lm -Wl,--end-group
	@echo 'Finished building target: $@'
	@echo ' '

default.size.stdout: $(EXECUTABLES) makefile objects.list $(OPTIONAL_TOOL_DEPS)
	arm-none-eabi-size  $(EXECUTABLES)
	@echo 'Finished building: $@'
	@echo ' '

SSM_ALT_BOUNCE_FW.list: $(EXECUTABLES) makefile objects.list $(OPTIONAL_TOOL_DEPS)
	arm-none-eabi-objdump -h -S $(EXECUTABLES) > "SSM_ALT_BOUNCE_FW.list"
	@echo 'Finished building: $@'
	@echo ' '

SSM_ALT_BOUNCE_FW.hex: $(EXECUTABLES) makefile objects.list $(OPTIONAL_TOOL_DEPS)
	arm-none-eabi-objcopy  -O ihex $(EXECUTABLES) "SSM_ALT_BOUNCE_FW.hex"
	@echo 'Finished building: $@'
	@echo ' '

SSM_ALT_BOUNCE_FW.srec: $(EXECUTABLES) makefile objects.list $(OPTIONAL_TOOL_DEPS)
	arm-none-eabi-objcopy  -O srec $(EXECUTABLES) "SSM_ALT_BOUNCE_FW.srec"
	@echo 'Finished building: $@'
	@echo ' '

# Other Targets
clean:
	-$(RM) SSM_ALT_BOUNCE_FW.elf SSM_ALT_BOUNCE_FW.hex SSM_ALT_BOUNCE_FW.list SSM_ALT_BOUNCE_FW.map SSM_ALT_BOUNCE_FW.srec default.size.stdout
	-@echo ' '

secondary-outputs: $(SIZE_OUTPUT) $(OBJDUMP_LIST) $(OBJCOPY_HEX) $(OBJCOPY_SREC)

fail-specified-linker-script-missing:
	@echo 'Error: Cannot find the specified linker script. Check the linker settings in the build configuration.'
	@exit 2

warn-no-linker-script-specified:
	@echo 'Warning: No linker script specified. Check the linker settings in the build configuration.'

.PHONY: all clean dependents main-build fail-specified-linker-script-missing warn-no-linker-script-specified

-include ../makefile.targets
