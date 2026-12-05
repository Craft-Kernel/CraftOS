# build inside wsl or linux. needs gcc (with -m32 support), binutils and
# qemu-system-i386.
#
# craft is two programs now, built separately:
#
#   kernel/   the craft kernel, which runs in ring 0 and owns the hardware
#   os/       craftos, which runs in ring 3 on top of it
#   common/   a little code and a few headers both of them use
#
# craftos is built first (build/craftos.elf), and then a copy of it goes
# inside the kernel (build/craft-kernel.elf), which loads it at boot. so the
# kernel is still the one file you boot.

CC      := gcc
LD      := ld
QEMU    := qemu-system-i386
# where qemu's sb16 plays its sound. pa is pulseaudio, which wslg has; try
# `make run AUDIO=sdl` (or alsa, or none) if that doesn't work for you.
AUDIO   ?= pa

BASE_CFLAGS := -m32 -march=i686 -std=gnu11 -O2 -g -Wall -Wextra \
               -ffreestanding -fno-pic -fno-pie -fno-stack-protector \
               -fno-asynchronous-unwind-tables -mgeneral-regs-only
ASFLAGS := -m32 -fno-pic -fno-pie

# the headers are sorted into folders (kernel/include, os/include/fs and so
# on), and every one of those folders is on that side's include path, so code
# can just say #include <fs.h> without caring which folder it's in. each side
# only ever sees its own headers and the common ones.
KERNEL_INCDIRS := $(shell find kernel/include common/include -type d)
OS_INCDIRS     := $(shell find os/include common/include -type d)
KERNEL_HEADERS := $(shell find kernel common -name '*.h')
OS_HEADERS     := $(shell find os common -name '*.h')

KERNEL_CFLAGS := $(BASE_CFLAGS) $(addprefix -I,$(KERNEL_INCDIRS))
OS_CFLAGS     := $(BASE_CFLAGS) $(addprefix -I,$(OS_INCDIRS))

# every .c and .S under each side's folder, each built into the same place
# under build/ (os/apps/tetris/draw.c becomes build/os/apps/tetris/draw.c.o).
# the common code gets built twice, once for each side, since each side
# brings its own version of things like io.h.
COMMON_SRCS := $(shell find common -name '*.c')
KERNEL_SRCS := $(shell find kernel -name '*.c' -o -name '*.S')
OS_SRCS     := $(shell find os -name '*.c' -o -name '*.S')
KERNEL_OBJS := $(patsubst %,build/%.o,$(KERNEL_SRCS)) $(patsubst common/%,build/kernel/common/%.o,$(COMMON_SRCS))
OS_OBJS     := $(patsubst %,build/%.o,$(OS_SRCS)) $(patsubst common/%,build/os/common/%.o,$(COMMON_SRCS))

KERNEL  := build/craft-kernel.elf
OS      := build/craftos.elf

.PHONY: all run clean

all: $(KERNEL)

$(OS): $(OS_OBJS) os/linker.ld
	$(LD) -m elf_i386 -T os/linker.ld -nostdlib -z noexecstack -o $@ $(OS_OBJS)

$(KERNEL): $(KERNEL_OBJS) kernel/linker.ld
	$(LD) -m elf_i386 -T kernel/linker.ld -nostdlib -z noexecstack -o $@ $(KERNEL_OBJS)

# the kernel's copy of craftos comes in through os_image.S, so it gets
# rebuilt whenever craftos does.
build/kernel/core/os_image.S.o: $(OS)

build/kernel/%.c.o: kernel/%.c $(KERNEL_HEADERS)
	@mkdir -p $(dir $@)
	$(CC) $(KERNEL_CFLAGS) -c $< -o $@

build/kernel/common/%.c.o: common/%.c $(KERNEL_HEADERS)
	@mkdir -p $(dir $@)
	$(CC) $(KERNEL_CFLAGS) -c $< -o $@

build/os/%.c.o: os/%.c $(OS_HEADERS)
	@mkdir -p $(dir $@)
	$(CC) $(OS_CFLAGS) -c $< -o $@

build/os/common/%.c.o: common/%.c $(OS_HEADERS)
	@mkdir -p $(dir $@)
	$(CC) $(OS_CFLAGS) -c $< -o $@

build/%.S.o: %.S
	@mkdir -p $(dir $@)
	$(CC) $(ASFLAGS) -c $< -o $@

# the pictures and fonts are pulled in by assets.S, so it rebuilds
# when any of them change. remake the pictures from pngs with
# tools/assets/img2cimg.py (see the readme).
build/os/fs/assets.S.o: $(shell find assets -name '*.cimg' -o -name '*.cfnt')

# and your own files in home/ are pulled in by files.S, the same way.
build/os/fs/files.S.o: $(shell find home -type f 2>/dev/null)

build:
	mkdir -p build

# opens a qemu window (needs wslg or an x server). the boot log also goes
# to this terminal over serial. the rtc runs on local time so the taskbar
# clock matches yours.
run: $(KERNEL)
	$(QEMU) -m 256M -kernel $(KERNEL) -serial stdio -rtc base=localtime -nic user,model=rtl8139 \
	        -audiodev $(AUDIO),id=snd0 -device sb16,audiodev=snd0

clean:
	rm -rf build

