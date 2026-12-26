OS32_TARGET ?= x86-pc98
OUT ?= out/$(OS32_TARGET)
RUST_APPS := $(file <apps)
NAMES := $(file <commands)
COMMANDS := $(filter $(basename $(wildcard *.c)),$(NAMES))
generation := $(shell cd "$(OS32_SDK)/bin" && python3 -B -c 'from os32_generations import OS32_KAPI_ABI_GENERATION; print(OS32_KAPI_ABI_GENERATION)')
ifneq ($(generation),6)
$(error OS32_SDK must provide KAPI ABI generation 6)
endif
ifeq ($(wildcard $(OS32_SDK)/rust/os32api/src/fe.rs),)
$(error OS32_SDK is older than this tree: rebuild it with make sdk)
endif
LIBS := libos32host.a libos32gfx2.a libos32msg.a
IN_tar := lib/microtar/microtar.c
CF_tar := -DMTAR_NO_STDIO -Ilib/microtar
CF_microtar := $(CF_tar) -ffunction-sections -fdata-sections
MK_imgview := --gfx
MK_osriview := --gfx --cui-only
include $(OS32_SDK)/command.mk

UTIL_NAMES := $(filter-out $(COMMANDS),$(NAMES))
SBASE_NAMES := $(basename $(notdir $(wildcard lib/sbase/*.c)))
UTIL_DEST := $(OUT)
CC := $(cc)
$(OUT)/utils/userland/cmds/utils/%.o: private UTIL_FLAGS += -Werror=old-style-definition
UTIL_CFLAGS := -std=gnu11 -Werror=implicit-function-declaration -Werror=implicit-int -Werror=vla \
    -ffreestanding -fno-pie -fno-stack-protector -nostdlib -fsigned-char -fno-short-enums \
    -D__OS32_USERLAND__ -I$(inc) -I$(inc)/os32 -include $(inc)/os32/os32_unit_stamp.h
UTIL_LINK = python3 -B $(bin)/link_guard.py --target $(OS32_TARGET) --ar $(prefix)ar $(prefix)ld \
    -m $(call sdk_value,SDK_TARGET_ELF_EMULATION) -T $(call sdk_value,SDK_TARGET_APP_LINK) \
    $(link) --gc-sections -L$(dir $(shell $(cc) -print-file-name=libc.a)) \
    -L$(dir $(shell $(cc) -print-libgcc-file-name))
UTIL_CRT := $(call sdk_value,SDK_TARGET_CRT_USER) $(extra)
UTIL_LIBS := -lc -lgcc
ifeq ($(OS32_TARGET),ppc-powermac)
UTIL_LIBS := $(nano) $(UTIL_LIBS)
else
UTIL_CRT += $(nano)
endif
include utils.mk

all: $(addsuffix .bin,$(UTIL_APPS))
$(addsuffix .bin,$(UTIL_APPS)): %.bin: %.elf $(mkos32x)
	$(prefix)objcopy -O binary $< $*.raw
	python3 -B $(bin)/mkos32x.py $*.raw $@ --target $(OS32_TARGET) --elf $<
