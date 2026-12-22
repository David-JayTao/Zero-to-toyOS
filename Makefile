# 分别构建裸机目标文件和可供 QEMU 加载的内核 ELF。
CROSS ?= riscv64-linux-gnu-
CC := $(CROSS)gcc
LD := $(CROSS)ld
QEMU ?= qemu-system-riscv64
ARCH := -march=rv64imac_zicsr_zifencei -mabi=lp64 -mcmodel=medany -mno-relax
CFLAGS := $(ARCH) -O2 -g -ffreestanding -fno-pie -fno-stack-protector \
          -msmall-data-limit=0 -Wall -Wextra -Werror -MMD -MP
KERNEL := build/kernel.elf
KOBJ := $(patsubst %.c,build/%.o,$(wildcard kernel/*.c)) \
        $(patsubst %.S,build/%.o,$(wildcard kernel/*.S))
QEMUFLAGS := -machine virt -m 128M -smp 1 -bios default \
             -display none -serial stdio -monitor none -kernel $(KERNEL)

.PHONY: all run clean
all: $(KERNEL)

$(KERNEL): $(KOBJ) kernel/kernel.ld
	$(LD) --no-relax -T kernel/kernel.ld -o $@ $(KOBJ)

build/%.o: %.c Makefile
	mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

build/%.o: %.S Makefile
	mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

run: $(KERNEL)
	$(QEMU) $(QEMUFLAGS)

clean:
	rm -rf -- build

-include $(KOBJ:.o=.d)
