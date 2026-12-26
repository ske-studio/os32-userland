OS32_TARGET ?= x86-pc98
OUT ?= out/$(OS32_TARGET)
COMMANDS := cal sleep
generation := $(shell cd "$(OS32_SDK)/bin" && python3 -B -c 'from os32_generations import OS32_KAPI_ABI_GENERATION; print(OS32_KAPI_ABI_GENERATION)')
ifneq ($(generation),6)
$(error OS32_SDK must provide KAPI ABI generation 6)
endif
include $(OS32_SDK)/command.mk
