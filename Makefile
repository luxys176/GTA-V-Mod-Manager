
TOOLCHAIN := $(OO_PS4_TOOLCHAIN)

PROJECT := GTAVModManager
BUILD := build

CC := clang++
LD := ld.lld

SOURCES := \
	src/main.cpp \
	src/renderer.cpp \
	src/graphics.cpp

OBJECTS := $(patsubst src/%.cpp,$(BUILD)/%.o,$(SOURCES))

CFLAGS := --target=x86_64-pc-freebsd12-elf \
	-fPIC -funwind-tables -c \
	-isysroot $(TOOLCHAIN) \
	-isystem $(TOOLCHAIN)/include \
	-isystem $(TOOLCHAIN)/include/c++/v1

LDFLAGS := -m elf_x86_64 -pie \
	--script $(TOOLCHAIN)/link.x \
	--eh-frame-hdr \
	-L$(TOOLCHAIN)/lib

LIBS := -lc -lkernel -lc++ -lSceVideoOut

all: eboot.bin

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/%.o: src/%.cpp | $(BUILD)
	$(CC) $(CFLAGS) -o $@ $<

eboot.bin: $(OBJECTS)
	$(LD) $(OBJECTS) -o $(BUILD)/$(PROJECT).elf \
		$(LDFLAGS) $(LIBS) $(TOOLCHAIN)/lib/crt1.o
	$(TOOLCHAIN)/bin/linux/create-fself \
		-in=$(BUILD)/$(PROJECT).elf \
		-out=$(BUILD)/$(PROJECT).oelf \
		--eboot "eboot.bin" \
		--paid 0x3800000000000011

clean:
	rm -rf $(BUILD) eboot.bin

.PHONY: all clean
