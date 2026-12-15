
TITLE := GTA V Mod Manager
VERSION := 1.00
TITLE_ID := GTMM00001

TOOLCHAIN := $(OO_PS4_TOOLCHAIN)
PROJECT := GTAVModManager
BUILD := build

UNAME_S := $(shell uname -s)

ifeq ($(UNAME_S),Linux)
    CXX := clang++
    CC := clang
    LD := ld.lld
    CDIR := linux
endif

ifeq ($(UNAME_S),Darwin)
    CXX := /usr/local/opt/llvm/bin/clang++
    CC := /usr/local/opt/llvm/bin/clang
    LD := /usr/local/opt/llvm/bin/ld.lld
    CDIR := macos
endif

SOURCES := \
    src/main.cpp \
    src/renderer.cpp \
    src/graphics.cpp \
    src/controller.cpp \
    src/ui.cpp \
    src/config.cpp

MINIZ_OBJECTS := \
    $(BUILD)/miniz.o \
    $(BUILD)/miniz_tdef.o \
    $(BUILD)/miniz_tinfl.o \
    $(BUILD)/miniz_zip.o

OBJECTS := \
    $(patsubst src/%.cpp,$(BUILD)/%.o,$(SOURCES)) \
    $(BUILD)/embedded_assets.o \
    $(MINIZ_OBJECTS)

CXXFLAGS := --target=x86_64-pc-freebsd12-elf \
    -fPIC -funwind-tables -c \
    -isysroot $(TOOLCHAIN) \
    -isystem $(TOOLCHAIN)/include \
    -isystem $(TOOLCHAIN)/include/c++/v1 \
    -Isrc \
    -Isrc/third_party

CFLAGS := --target=x86_64-pc-freebsd12-elf \
    -fPIC -c \
    -DMINIZ_NO_TIME \
    -isysroot $(TOOLCHAIN) \
    -Isrc/third_party

LIBS := -lc -lkernel -lc++ -lSceVideoOut \
    -lScePad -lSceUserService

LDFLAGS := -m elf_x86_64 -pie \
    --script $(TOOLCHAIN)/link.x \
    --eh-frame-hdr \
    -L$(TOOLCHAIN)/lib \
    $(LIBS) \
    $(TOOLCHAIN)/lib/crt1.o

all: eboot.bin

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/%.o: src/%.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -o $@ $<

$(BUILD)/embedded_assets.cpp: assets/Velora.sprx assets/Velora.zip tools/embed_assets.py | $(BUILD)
	python3 tools/embed_assets.py

$(BUILD)/embedded_assets.o: $(BUILD)/embedded_assets.cpp
	$(CXX) $(CXXFLAGS) -o $@ $<

$(BUILD)/miniz.o: src/third_party/miniz.c | $(BUILD)
	$(CC) $(CFLAGS) -o $@ $<

$(BUILD)/miniz_tdef.o: src/third_party/miniz_tdef.c | $(BUILD)
	$(CC) $(CFLAGS) -o $@ $<

$(BUILD)/miniz_tinfl.o: src/third_party/miniz_tinfl.c | $(BUILD)
	$(CC) $(CFLAGS) -o $@ $<

$(BUILD)/miniz_zip.o: src/third_party/miniz_zip.c | $(BUILD)
	$(CC) $(CFLAGS) -o $@ $<

eboot.bin: $(OBJECTS)
	$(LD) $(OBJECTS) -o $(BUILD)/$(PROJECT).elf $(LDFLAGS)
	$(TOOLCHAIN)/bin/$(CDIR)/create-fself \
	    -in=$(BUILD)/$(PROJECT).elf \
	    -out=$(BUILD)/$(PROJECT).oelf \
	    --eboot "eboot.bin" \
	    --paid 0x3800000000000011

clean:
	rm -rf $(BUILD) eboot.bin

.PHONY: all clean
