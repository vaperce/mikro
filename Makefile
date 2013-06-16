# Makefile

-include Makefile.rules

KERNEL_NAME = mikro
KERNEL_IMG 	= $(BUILD_PATH)$(KERNEL_PATH)$(KERNEL_NAME)
STAGE1_BIN = $(BUILD_PATH)bootloader/stage1/$(ARCH_GENERIC)/stage1.bin
STAGE2_BIN = $(BUILD_PATH)bootloader/stage2/$(ARCH_GENERIC)/stage2.bin
FLOPPY = mikro-bootloader-$(ARCH)-floppy.img
VDISK = mikro-$(ARCH)-hdd.img
MNT_POINT = vdisk
EMUL?=qemu

#verbose?
ifeq ($(VERBOSE), 1)
	MAKEFLAGS =
else
	MAKEFLAGS = --silent --no-print-directory
endif

build_daemon_list=$(foreach d, $1, $(addprefix $(BUILD_PATH)$(USERLAND_PATH)$(d)/, $d))
DAEMONS = $(call build_daemon_list, $(BOOT_DAEMONS))

SUBDIRS	= $(BOOTLOADER_PATH) $(KERNEL_PATH) $(USERLAND_PATH)

.PHONY: kernel bootloader vdisk

include Makefile.subdirs

kernel:
	$(MAKE) -C $(KERNEL_PATH) BUILD_PATH=$(BUILD_PATH)kernel/

bootloader:
	$(MAKE) -C ./bootloader/ BUILD_PATH=$(BUILD_PATH)bootloader/

userland:
	$(MAKE) -C $(USERLAND_PATH)

boot: all vdisk $(EMUL)

boot-test: all vdisk $(EMUL)-test

boot-kernel: kernel $(EMUL)-kernel

boot-bootloader: $(BUILD_PATH)$(FLOPPY) $(EMUL)-bootloader

boot-debug: all vdisk $(EMUL)-debug

boot-debug-monitor: all vdisk $(EMUL)-debug-monitor

## Emulators managment

qemu:
	$(QEMU) $(QEMU_OPTION) -serial file:serial.out -monitor stdio -hda $(BUILD_PATH)$(VDISK)

qemu-test:
	$(QEMU) $(QEMU_OPTION) -serial tcp:127.0.0.1:33333 -hda $(BUILD_PATH)$(VDISK)

qemu-kernel:
	$(QEMU) $(QEMU_OPTION) -serial file:serial.out -monitor stdio -kernel $(KERNEL_IMG)

qemu-bootloader:
	$(QEMU) $(QEMU_OPTION) -serial file:serial.out -monitor stdio -fda $(BUILD_PATH)$(FLOPPY)

qemu-debug:
	$(QEMU) $(QEMU_OPTION) -serial file:serial.out -hda $(BUILD_PATH)$(VDISK) -s -S&
	sleep 1
	$(GDB) $(KERNEL_IMG)_debug

qemu-debug-monitor:
	$(QEMU) $(QEMU_OPTION) -serial file:serial.out  -monitor stdio -s -S -hda $(BUILD_PATH)$(VDISK)

bochs:
	$(ECHO) 6 | $(BOCHS)  -q 'megs:256' 'boot:disk' 'ata0-master: type=disk, path="$(BUILD_PATH)$(VDISK)"' 'com1: enabled=1, mode=file, dev=serial.out'

bochs-debug:
	$(ECHO) 6 | $(BOCHS)-gdb  -q 'megs:256' 'boot:disk' 'ata0-master: type=disk, path="$(BUILD_PATH)$(VDISK)"' 'gdbstub: enabled=1, port=1234, text_base=0, data_base=0, bss_base=0' 'log: bochsout.txt' 'com1: enabled=1, mode=file, dev=serial.out'&
	sleep 1
	$(GDB) $(KERNEL_IMG)_debug

bochs-kernel:
	$(ECHO) "Not implemented"

bochs-debug-monitor:
	$(ECHO) "Not implemented with bochs"

bochs-bootloader:
	$(ECHO) 6 | $(BOCHS)  -q 'megs:256' 'boot:floppy' 'floppya: 1_44=$(BUILD_PATH)$(FLOPPY), status=inserted'

vbox:
	./$(TOOL_PATH)boot-virtualbox.sh $(BUILD_PATH)$(VDISK) $(BUILD_PATH)$(VDISK).vdi

vbox-debug:
	./$(TOOL_PATH)boot-virtualbox.sh $(BUILD_PATH)$(VDISK) $(BUILD_PATH)$(VDISK).vdi
	sleep 5
	cd tools/; $(GDB) $(KERNEL_IMG)_debug

## Files managment

$(BUILD_PATH)$(FLOPPY): bootloader
	cat $(STAGE1_BIN) $(STAGE2_BIN) /dev/zero | dd of=$@ bs=512 count=2880

vdisk: kernel $(BOOTLOADER)-vdisk
	./$(TOOL_PATH)generate-bootloader-conf.sh $(BOOTLOADER) $(BOOTLOADER_CONFIG_FILE) --args="$(KERNEL_ARGS)" --daemons="$(BOOT_DAEMONS)"
	./$(TOOL_PATH)cp-img-$(ARCH)-$(HOST).sh $(BUILD_PATH)$(VDISK) $(MNT_POINT) $(KERNEL_IMG) $(BOOTLOADER_CONFIG_FILE) $(DAEMONS) $(EXTRA_FILES)

stackdump:
	$(PYTHON2) tools/stack.py $(ADDR2LINE) $(KERNEL_IMG)_debug serial.out

clean::
	$(RM) $(BUILD_PATH)$(FLOPPY)

distclean::
	$(RM) -R build-* $(MNT_POINT) Makefile.rules $(MIKROB_CONFIG)
	@$(ECHO) "\t[RM] build-* $(MNT_POINT) Makefile.rules"


## Bootloader rules

mikrob-vdisk:
	$(MKDIR) -p $(MNT_POINT)
	if [ ! -f $(BUILD_PATH)$(VDISK) ]; \
		then ./$(TOOL_PATH)mk-img-$(ARCH)-$(HOST).sh $(BUILD_PATH)$(VDISK) ;\
	fi
	dd if=$(STAGE1_BIN) of=$(BUILD_PATH)$(VDISK) conv=notrunc bs=1 count=440
	dd if=$(STAGE2_BIN) of=$(BUILD_PATH)$(VDISK) conv=notrunc seek=1 obs=512

extlinux-vdisk:
	$(MKDIR) -p $(MNT_POINT)
	if [ ! -f $(BUILD_PATH)$(VDISK) ]; \
	then ./$(TOOL_PATH)mk-img-$(ARCH)-$(HOST).sh $(BUILD_PATH)$(VDISK) &&\
		./$(TOOL_PATH)install-extlinux.sh $(BUILD_PATH)$(VDISK) $(MNT_POINT);\
	fi

Makefile.rules:
	./configure

# EOF
