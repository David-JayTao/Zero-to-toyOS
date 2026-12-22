# 分别构建裸机目标文件和可供 QEMU 加载的内核 ELF。
CROSS ?= riscv64-linux-gnu-
CC := $(CROSS)gcc
LD := $(CROSS)ld
OBJCOPY := $(CROSS)objcopy
QEMU ?= qemu-system-riscv64
ARCH := -march=rv64imac_zicsr_zifencei -mabi=lp64 -mcmodel=medany -mno-relax
CPPFLAGS += -Iinclude
CFLAGS := $(ARCH) -O2 -g -ffreestanding -fno-pie -fno-stack-protector \
          -msmall-data-limit=0 -Wall -Wextra -Werror -MMD -MP
KERNEL := build/kernel.elf
KOBJ := $(patsubst %.c,build/%.o,$(wildcard kernel/*.c)) \
        $(patsubst %.S,build/%.o,$(wildcard kernel/*.S))
UOBJ := $(patsubst %.c,build/%.o,$(wildcard user/*.c)) \
        $(patsubst %.S,build/%.o,$(wildcard user/*.S))
QEMUFLAGS := -machine virt -m 128M -smp 1 -bios default \
             -display none -serial stdio -monitor none -kernel $(KERNEL)

.PHONY: all run test clean
all: $(KERNEL)

$(KERNEL): $(KOBJ) kernel/kernel.ld
	$(LD) --no-relax -T kernel/kernel.ld -o $@ $(KOBJ)

build/user.elf: $(UOBJ) user/user.ld
	$(LD) --no-relax -T user/user.ld -o $@ $(UOBJ)

build/user.bin: build/user.elf
	$(OBJCOPY) -O binary $< $@

build/kernel/user_image.o: build/user.bin

build/%.o: %.c Makefile
	mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

build/%.o: %.S Makefile
	mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

run: $(KERNEL)
	$(QEMU) $(QEMUFLAGS)

test:
	$(MAKE) clean
	$(MAKE) all
	bash tests/test.sh $(QEMU) $(QEMUFLAGS)

clean:
	rm -rf -- build

-include $(KOBJ:.o=.d) $(UOBJ:.o=.d)
