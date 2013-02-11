# Makefile

include Makefile.rules

KERNEL_NAME = mikro
KERNEL_PATH	= ./kernel/
BUILD_PATH = ./build-$(ARCH)/
KERNEL_IMG 	= $(BUILD_PATH)$(KERNEL_PATH)$(KERNEL_NAME)
STAGE1_BIN = $(BUILD_PATH)bootloader/stage1/$(ARCH)/stage1.bin
STAGE2_BIN = $(BUILD_PATH)bootloader/stage2/stage2.bin
FLOPPY = mikro-$(ARCH).img

SUBDIRS	= ./kernel/ ./bootloader/

.PHONY: kernel bootloader

include Makefile.subdirs

kernel:
	$(MAKE) -C ./kernel/ BUILD_PATH=../$(BUILD_PATH)kernel

bootloader:
	$(MAKE) -C ./bootloader/ BUILD_PATH=../$(BUILD_PATH)bootloader

boot: all
	$(QEMU) -monitor stdio -kernel $(KERNEL_IMG)

boot-bootloader: $(BUILD_PATH)$(FLOPPY)
	$(QEMU) -monitor stdio -fda $<

$(BUILD_PATH)$(FLOPPY): bootloader
	cat $(STAGE1_BIN) $(STAGE2_BIN) /dev/zero | dd of=$@ bs=512 count=2880

clean::
	$(RM) $(BUILD_PATH)$(FLOPPY)

distclean::
	$(RM) -R build-* Makefile.rules

Makefile.rules:
	./configure

# EOF
