CC := riscv64-unknown-elf-gcc
AS := riscv64-unknown-elf-as
LD := riscv64-unknown-elf-ld
OBJCOPY := riscv64-unknown-elf-objcopy
QEMU := qemu-system-riscv32

FILES_H := common.h types.h kernel.h O5.h sbi.h strings.h io.h shell.h proc.h
FILES_O := boot.o switch.o kernel.o O5.o sbi.o strings.o io.o shell.o proc.o img_a.o img_b.o
X := O5

C_STD := c99
ARCH := rv32g
ABI := ilp32

LINK_ARGS := -nostdlib

CFLAGS := -std=$(C_STD) -march=$(ARCH) -mabi=$(ABI)
# user programs: pc-relative code, no libc, no implicit memset/memcpy calls
PROG_CFLAGS := $(CFLAGS) -O2 -mcmodel=medany -fno-pic -ffreestanding -fno-tree-loop-distribute-patterns -fno-stack-protector

all: link

# kernel objects
%.o: %.c $(FILES_H)
	$(CC) $(CFLAGS) -c -o $@ $<

%.o: %.s
	$(AS) -march=$(ARCH) -mabi=$(ABI) -o $@ $<

# user programs: .c -> .o -> flat .bin -> linkable image object
prog_%.o: prog_%.c user.h
	$(CC) $(PROG_CFLAGS) -c -o $@ $<

prog_%.elf: prog_%.o prog.ld
	$(LD) -nostdlib -m elf32lriscv -T prog.ld $< -o $@

prog_%.bin: prog_%.elf
	$(OBJCOPY) -O binary $< $@

# section .prog_a / .prog_b is placed at its fixed address by kernel.ld
img_%.o: prog_%.bin
	$(OBJCOPY) -I binary -O elf32-littleriscv -B riscv:rv32 --rename-section .data=.prog_$*,alloc,load,readonly,data,contents $< $@

.SECONDARY:

link: $(FILES_O) kernel.ld
	$(LD) $(LINK_ARGS) -T kernel.ld -m elf32lriscv $(FILES_O) -o $(X)

run: link
	$(QEMU) -machine virt -nographic -kernel $(X) -bios fw_dynamic32.bin

clean:
	rm -f $(X)
	rm -f *.o prog_*.elf prog_*.bin

opensbi:
	git clone https://github.com/riscv-software-src/opensbi.git
	cd opensbi; \
	  make CROSS_COMPILE=riscv64-linux-gnu- ARCH=riscv PLATFORM_RISCV_XLEN=32 PLATFORM=generic; \
	  cp build/platform/generic/firmware/fw_dynamic.bin ../fw_dynamic32.bin;

opensbi-clean:
	rm -rf opensbi
	rm -f fw_*.bin