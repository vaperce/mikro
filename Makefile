# Makefile

include Makefile.rules

KERNEL_NAME = mikro
KERNEL_PATH	= ./kernel/
BUILD_PATH = ./build-$(ARCH)/
INCLUDE_PATH = ./include/
INCLUDE_PATH_ARCH = ./include/$(ARCH_GENERIC)
TOOL_PATH = ./tools/
KERNEL_IMG 	= $(BUILD_PATH)$(KERNEL_PATH)$(KERNEL_NAME)
STAGE1_BIN = $(BUILD_PATH)bootloader/stage1/$(ARCH)/stage1.bin
STAGE2_BIN = $(BUILD_PATH)bootloader/stage2/$(ARCH_GENERIC)/stage2.bin
FLOPPY = mikro-bootloader-$(ARCH)-floppy.img
VDISK = mikro-$(ARCH)-hdd.img
MNT_POINT = vdisk

SUBDIRS	= ./kernel/ ./bootloader/

.PHONY: kernel bootloader vdisk

include Makefile.subdirs

kernel:
	$(MAKE) -C ./kernel/ BUILD_PATH=../$(BUILD_PATH)./kernel/ \
											 INCLUDE_PATH=../$(INCLUDE_PATH)

bootloader:
	$(MAKE) -C ./bootloader/ BUILD_PATH=../$(BUILD_PATH)./bootloader/ \
											 		 INCLUDE_PATH=../$(INCLUDE_PATH)

boot: all vdisk
	$(QEMU) -monitor stdio -hda $(BUILD_PATH)$(VDISK)

boot-kernel: kernel
	$(QEMU) -monitor stdio -kernel $(KERNEL_IMG)

boot-bootloader: $(BUILD_PATH)$(FLOPPY)
	$(QEMU) -monitor stdio -fda $<

$(BUILD_PATH)$(FLOPPY): bootloader
	cat $(STAGE1_BIN) $(STAGE2_BIN) /dev/zero | dd of=$@ bs=512 count=2880

vdisk: bootloader kernel
	$(MKDIR) -p $(MNT_POINT)
	if [ ! -f $(BUILD_PATH)$(VDISK) ]; \
		then ./$(TOOL_PATH)mk-img-$(ARCH)-$(HOST).sh $(BUILD_PATH)$(VDISK) ;\
	fi
	dd if=$(STAGE1_BIN) of=$(BUILD_PATH)$(VDISK) conv=notrunc bs=1 count=440
	dd if=$(STAGE2_BIN) of=$(BUILD_PATH)$(VDISK) conv=notrunc seek=1 obs=512
	./$(TOOL_PATH)cp-img-$(ARCH)-$(HOST).sh $(BUILD_PATH)$(VDISK) $(MNT_POINT) $(KERNEL_IMG)

clean::
	$(RM) $(BUILD_PATH)$(FLOPPY)

distclean::
	$(RM) -R build-* $(MNT_POINT) Makefile.rules

Makefile.rules:
	./configure

# EOF
