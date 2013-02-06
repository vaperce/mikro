# Makefile

AS=as
ASFLAGS=
OBJCOPY=objcopy

.PHONY: boot

all: boot0.bin

%.bin: %.o
	$(OBJCOPY) $< -O binary $@ 

%.o: %.s
	$(AS) $(ASFLAGS) -o $@ $<

boot: boot0.bin
	qemu-system-i386 -fda $<

clean:
	rm -f *.bin

# EOF
