
TITLE := GTA V Mod Manager
VERSION := 1.00
TITLE_ID := GTMM00001

TOOLCHAIN := $(OO_PS4_TOOLCHAIN)
PROJECT := GTAVModManager
INTDIR := build

UNAME_S := $(shell uname -s)

ifeq ($(UNAME_S),Linux)
    CC := clang
    CXX := clang++
    LD := ld.lld
endif

ifeq ($(UNAME_S),Darwin)
    CC := /usr/local/opt/llvm/bin/clang
    CXX := /usr/local/opt/llvm/bin/clang++
    LD := /usr/local/opt/llvm/bin/ld.lld
endif

SOURCES := $(wildcard src/*.cpp)
OBJECTS := $(patsubst src/%.cpp,$(INTDIR)/%.o,$(SOURCES))

CFLAGS := --target=x86_64-pc-freebsd12-elf \
    -fPIC -funwind-tables -c \
    -isysroot $(TOOLCHAIN) \
    -isystem $(TOOLCHAIN)/include

CXXFLAGS := $(CFLAGS) \
    -isystem $(TOOLCHAIN)/include/c++/v1

LIBS := -lc -lkernel -lc++ -lSceVideoOut

LDFLAGS := -m elf_x86_64 -pie \
    --script $(TOOLCHAIN)/link.x \
    --eh-frame-hdr \
    -L$(TOOLCHAIN)/lib \
    $(LIBS) \
    $(TOOLCHAIN)/lib/crt1.o

all: eboot.bin

$(INTDIR):
	mkdir -p $(INTDIR)

$(INTDIR)/%.o: src/%.cpp | $(INTDIR)
	$(CXX) $(CXXFLAGS) -o $@ $<

eboot.bin: $(OBJECTS)
	$(LD) $(OBJECTS) -o $(INTDIR)/$(PROJECT).elf $(LDFLAGS)
	$(TOOLCHAIN)/bin/$(shell echo linux)/create-fself \
	    -in=$(INTDIR)/$(PROJECT).elf \
	    -out=$(INTDIR)/$(PROJECT).oelf \
	    --eboot "eboot.bin" \
	    --paid 0x3800000000000011

clean:
	rm -rf $(INTDIR) eboot.bin

.PHONY: all clean
