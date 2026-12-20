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

ifndef PS2SDK
$(error PS2SDK is not set. Configure PS2DEV/PS2SDK as described in docs/build.md.)
endif

all: $(EE_BIN)

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal

clean:
	rm -f $(EE_BIN) $(EE_OBJS)

.PHONY: all clean
