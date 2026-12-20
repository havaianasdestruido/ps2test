# PS2TEST - PlayStation 2 diagnostic suite (EE build)
#
# Requires a configured PS2DEV/PS2SDK toolchain. See docs/build.md.

EE_BIN = PS2TEST.elf

# Add a directory here when a new module is introduced. C and C++ sources are
# discovered at the top level of each listed directory.
EE_SRC_DIRS = \
	src \
	src/app \
	src/common \
	src/controller \
	src/graphics \
	src/localization \
	src/storage

EE_SRCS  = $(foreach dir,$(EE_SRC_DIRS),$(wildcard $(dir)/*.c))
EE_SRCS += $(foreach dir,$(EE_SRC_DIRS),$(wildcard $(dir)/*.cpp))
EE_OBJS  = $(EE_SRCS:.c=.o)
EE_OBJS := $(EE_OBJS:.cpp=.o)

EE_INCS = -I. \
	-Iinclude \
	-Isrc \
	-Isrc/app \
	-Isrc/common \
	-Isrc/controller \
	-Isrc/graphics \
	-Isrc/localization \
	-Isrc/storage

EE_CFLAGS += -std=gnu99 -D__PS2__ -DPS2 -DNEWLIB_PORT_AWARE
EE_LIBS = -lpad -ldraw -lgraph -lmath3d -lpacket -ldma -lfileXio -lpatches -lmc -lhdd -lm -lc

# Optional bootable-ISO packaging. genisoimage is not part of PS2SDK.
ISO_TOOL ?= genisoimage
ISO_OUTPUT ?= PS2TEST.iso
ISO_STAGING ?= iso_staging

ifndef PS2SDK
$(error PS2SDK is not set. Configure PS2DEV/PS2SDK as described in docs/build.md.)
endif

all: $(EE_BIN)

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal

iso: $(EE_BIN)
	@command -v $(ISO_TOOL) >/dev/null 2>&1 || { echo "$(ISO_TOOL) not found"; exit 1; }
	rm -rf $(ISO_STAGING)
	mkdir -p $(ISO_STAGING)
	cp $(EE_BIN) $(ISO_STAGING)/BOOT.ELF
	printf 'BOOT2 = cdrom0:\\BOOT.ELF;1\nVER = 1.00\nVMODE = NTSC\n' > $(ISO_STAGING)/SYSTEM.CNF
	$(ISO_TOOL) -quiet -iso-level 2 -o $(ISO_OUTPUT) $(ISO_STAGING)

clean:
	rm -f $(EE_BIN) $(EE_OBJS)

clean-iso:
	rm -rf $(ISO_STAGING) $(ISO_OUTPUT)

.PHONY: all clean clean-iso iso
