UTIL_APPS := $(addprefix $(UTIL_DEST)/,$(UTIL_NAMES))
UTIL_SBASE := $(wildcard lib/sbase/libutil/*.c lib/sbase/libutf/*.c)
UTIL_ZLIB := $(wildcard lib/zlib/*.c)
UTIL_OBJ := $(UTIL_DEST)/utils
UTIL_FLAGS := -I. -Os -ffunction-sections -fdata-sections -MMD -MP
UTIL_SRC := $(UTIL_SBASE) $(UTIL_ZLIB) $(wildcard lib/nkf/*.c) lib/zlib/test/minigzip.c userland/cmds/utils/gunzip.c $(addprefix lib/sbase/,$(addsuffix .c,$(SBASE_NAMES)))
MEDIA_PATENT ?= 0
MEDIA_CMD := $(wildcard userland/cmds/mplay/*.c)
MEDIA_CORE := $(wildcard userland/lib/media/*.c)
MEDIA_AC3 := $(wildcard lib/media/ac3/*.c)
MEDIA_CODEC := $(MEDIA_AC3) $(wildcard lib/media/tremor/*.c lib/media/ogg/*.c)
MEDIA_EGG := lib/media/nestegg/src/nestegg.c
media_obj = $(patsubst %.c,$(UTIL_OBJ)/%.o,$(1))
ifeq ($(MEDIA_PATENT),1)
MEDIA_PAT := $(wildcard userland/lib/media/patent/*.c)
MEDIA_CODEC += $(wildcard lib/media/aacdec/*.c lib/media/h264bsd/*.c)
$(UTIL_OBJ)/userland/lib/media/formats.o: private UTIL_FLAGS += -DMEDIA_PATENT=1
endif
MPLAY_SRC := $(MEDIA_CMD) $(MEDIA_CORE) $(MEDIA_PAT) $(MEDIA_CODEC) $(MEDIA_EGG)
UTIL_SRC += $(MPLAY_SRC)
EDIT_SRC := $(wildcard userland/cmds/edit/*.c)
UTIL_SRC += $(EDIT_SRC)
$(call media_obj,$(EDIT_SRC)): private UTIL_FLAGS += -O2 -Wall
MEDIA_INC := $(addprefix -I,userland/lib/media $(addprefix lib/media/,pl_mpeg minimp3 ogg tremor nestegg/include ac3 aacdec h264bsd))
$(call media_obj,$(MEDIA_CMD)): private UTIL_FLAGS += -Wall -Iuserland/lib/media -I$(OUT)/gen/i18n
$(call media_obj,$(MEDIA_CORE) $(MEDIA_PAT)): private UTIL_FLAGS += -O2 -Wall $(MEDIA_INC)
$(call media_obj,$(MEDIA_CODEC)): private UTIL_FLAGS += -O2 -DHAVE_ALLOCA_H -Ilib/media/ogg -Ilib/media/tremor
$(call media_obj,$(MEDIA_EGG)): private UTIL_FLAGS += -O2 -DNDEBUG -Ilib/media/nestegg/include
ifeq ($(OS32_TARGET),x86-pc98)
$(call media_obj,$(MEDIA_CORE) $(MEDIA_AC3)): private UTIL_FLAGS += -march=i486 -mtune=pentium2
$(call media_obj,userland/lib/media/mpv_vlc.c): private UTIL_FLAGS += -fomit-frame-pointer
endif
UTIL_OBJECTS := $(addprefix $(UTIL_OBJ)/,$(UTIL_SRC:.c=.o))
$(UTIL_OBJ)/lib/sbase/%.o: private UTIL_FLAGS += -include userland/cmds/utils/compat.h
$(addprefix $(UTIL_OBJ)/lib/sbase/,cmp.o cksum.o printf.o od.o): private UTIL_FLAGS += -include userland/cmds/utils/format.h
$(addprefix $(UTIL_OBJ)/lib/sbase/,md5sum.o sha256sum.o) $(UTIL_OBJ)/lib/zlib/test/minigzip.o: private UTIL_FLAGS += -include userland/cmds/utils/largefile.h
$(UTIL_OBJ)/lib/sbase/uuencode.o: private UTIL_FLAGS += -include userland/cmds/utils/uuencode.h
$(UTIL_OBJ)/lib/nkf/%.o: private UTIL_FLAGS += -include userland/cmds/utils/nkf.h
$(UTIL_OBJ)/lib/zlib/%.o: private UTIL_FLAGS += -Ilib/zlib -DHAVE_UNISTD_H
$(UTIL_OBJ)/lib/zlib/gzwrite.o: private UTIL_FLAGS += -include userland/cmds/utils/zlib.h
$(UTIL_OBJECTS): $(UTIL_OBJ)/%.o: %.c utils.mk Makefile $(sdk_rules)
	@mkdir -p $(@D)
	$(CC) $(UTIL_CFLAGS) $(UTIL_FLAGS) -c $< -o $@
-include $(UTIL_OBJECTS:.o=.d)

$(addprefix $(UTIL_DEST)/,$(addsuffix .elf,$(SBASE_NAMES))): $(UTIL_DEST)/%.elf: $(UTIL_OBJ)/lib/sbase/%.o $(addprefix $(UTIL_OBJ)/,$(UTIL_SBASE:.c=.o))
$(UTIL_DEST)/gunzip.elf: private UTIL_WRAP := --wrap=main
$(UTIL_DEST)/gunzip.elf: $(UTIL_OBJ)/userland/cmds/utils/gunzip.o
$(UTIL_DEST)/gzip.elf $(UTIL_DEST)/gunzip.elf: $(UTIL_OBJ)/lib/zlib/test/minigzip.o $(addprefix $(UTIL_OBJ)/,$(UTIL_ZLIB:.c=.o))
$(UTIL_DEST)/nkf.elf: $(UTIL_OBJ)/lib/nkf/nkf.o $(UTIL_OBJ)/lib/nkf/utf8tbl.o
MPLAY_LIBS := $(OS32_SDK)/crt/out.o $(addprefix $(OS32_SDK)/lib/,libos32cd.a libos32sndl.a libdrflac.a libos32gfx2.a libos32msg.a)
$(UTIL_DEST)/mplay.elf: private UTIL_ARCHIVES := $(MPLAY_LIBS)
$(UTIL_DEST)/mplay.elf: $(call media_obj,$(MPLAY_SRC)) $(MPLAY_LIBS)
$(call media_obj,$(MEDIA_CMD)): $(messages)
$(UTIL_OBJ)/userland/lib/media/formats.o: $(OUT)/media-patent.flags
EDIT_LIBS := $(addprefix $(OS32_SDK)/lib/,libos32gfx2.a libos32math.a)
$(UTIL_DEST)/edit.elf: private UTIL_ARCHIVES := $(EDIT_LIBS)
$(UTIL_DEST)/edit.elf: $(call media_obj,$(EDIT_SRC)) $(EDIT_LIBS)
.PHONY: media-patent-force
$(OUT)/media-patent.flags: media-patent-force
	@mkdir -p $(@D); echo $(MEDIA_PATENT) | cmp -s - $@ || echo $(MEDIA_PATENT) > $@
$(UTIL_DEST)/seq.elf $(UTIL_DEST)/printf.elf: private UTIL_FLOAT := -u _printf_float
$(foreach name,$(UTIL_NAMES),$(eval $(UTIL_DEST)/$(name).elf: $(call cmd_crt,$(name)) $(call cmd_nano,$(name))))
$(addsuffix .elf,$(UTIL_APPS)): $(UTIL_DEST)/%.elf: $(call sdk_value,SDK_TARGET_APP_LINK) $(sdk_rules)
	$(UTIL_LINK) $(UTIL_WRAP) $(if $(call cmd_nano,$*),$(UTIL_FLOAT)) -o $@ $(UTIL_CRT) $(filter $(UTIL_OBJ)/%.o,$^) $(UTIL_LIBS)
