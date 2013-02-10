# Makefile

STAGE1=stage1.bin
STAGE2_DUMMY=stage2_dummy.bin
FLOPPY=floppy-test

LD=ld
AS=as
OBJCOPY=objcopy

.PHONY: boot bochs

all: $(STAGE1) $(STAGE2_DUMMY)

%.bin: %.o
	$(LD) -Ttext 0x7c00 --oformat binary -o $@ $<

%.o: %.s
	$(AS) $(ASFLAGS) -o $@ $<

boot: $(FLOPPY)
	qemu-system-i386 -monitor stdio -fda $<

bochs: $(FLOPPY)
	bochs -q 'boot:floppy' 'floppya: 1_44=$<, status=inserted'

$(FLOPPY): $(STAGE1) $(STAGE2_DUMMY)
	cat $(STAGE1) $(STAGE2_DUMMY) /dev/zero | dd of=$@ bs=512 count=2880

clean:
	rm -f *.bin *.o $(FLOPPY)

# EOF
