TITLE := GTA V Mod Manager
VERSION := 1.00
TITLE_ID := GTMM00001
CONTENT_ID := IV0000-GTMM00001_00-GTAVMODMANAGER01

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
    src/config.cpp \
    src/installer_core.cpp

C_SOURCES := \
    src/third_party/miniz.c \
    src/third_party/miniz_tdef.c \
    src/third_party/miniz_tinfl.c \
    src/third_party/miniz_zip.c

OBJECTS := \
    $(patsubst src/%.cpp,$(BUILD)/%.o,$(SOURCES)) \
    $(patsubst src/third_party/%.c,$(BUILD)/third_party/%.o,$(C_SOURCES)) \
    $(BUILD)/embedded_assets.o

COMMON_FLAGS := --target=x86_64-pc-freebsd12-elf \
    -fPIC -funwind-tables -D_POSIX_C_SOURCE=200809L -DNDEBUG -DMINIZ_NO_STDIO -DMINIZ_NO_TIME \
    -isysroot $(TOOLCHAIN) \
    -isystem $(TOOLCHAIN)/include \
    -isystem $(TOOLCHAIN)/include/c++/v1 \
    -Isrc -Isrc/third_party

CXXFLAGS := $(COMMON_FLAGS) -std=c++17 -c
CFLAGS := $(COMMON_FLAGS) -std=c11 -c

LIBS := -lc -lkernel -lc++ -lSceVideoOut \
    -lScePad -lSceUserService -lSceSysmodule

LDFLAGS := -m elf_x86_64 -pie \
    --script $(TOOLCHAIN)/link.x \
    --eh-frame-hdr \
    -L$(TOOLCHAIN)/lib \
    $(LIBS) \
    $(TOOLCHAIN)/lib/crt1.o

all: eboot.bin

$(BUILD):
	mkdir -p $(BUILD) $(BUILD)/third_party

$(BUILD)/%.o: src/%.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -o $@ $<

$(BUILD)/third_party/%.o: src/third_party/%.c | $(BUILD)
	$(CC) $(CFLAGS) -o $@ $<

$(BUILD)/embedded_assets.cpp: assets/Velora.sprx assets/Velora.zip tools/embed_assets.py | $(BUILD)
	python3 tools/embed_assets.py

$(BUILD)/embedded_assets.o: $(BUILD)/embedded_assets.cpp
	$(CXX) $(CXXFLAGS) -o $@ $<

eboot.bin: $(OBJECTS)
	$(LD) $(OBJECTS) -o $(BUILD)/$(PROJECT).elf $(LDFLAGS)
	$(TOOLCHAIN)/bin/$(CDIR)/create-fself \
	    -in=$(BUILD)/$(PROJECT).elf \
	    -out=$(BUILD)/$(PROJECT).oelf \
	    --eboot "eboot.bin" \
	    --paid 0x3800000000000011

clean:
	rm -rf $(BUILD) eboot.bin sce_sys pkg.gp4 *.pkg

.PHONY: all clean
