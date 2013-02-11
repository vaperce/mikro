# Makefile

include Makefile.rules

KERNEL_NAME = mikro
KERNEL_PATH	= ./kernel/
BUILD_PATH = ./build-$(ARCH)/
KERNEL_IMG 	= $(BUILD_PATH)$(KERNEL_NAME)
STAGE1_BIN = $(BUILD_PATH)bootloader/stage1/$(ARCH)/stage1.bin
STAGE2_BIN = $(BUILD_PATH)bootloader/stage2/stage2.bin
FLOPPY = mikro-$(ARCH).img

SUBDIRS		= $(KERNEL_PATH) ./bootloader/

export KERNEL_NAME

.PHONY: kernel bootloader clean distclean boot

all:
	for I in $(SUBDIRS);			\
	do					\
		$(MAKE) -C $$I BUILD_PATH=../$(BUILD_PATH)$$I || exit 1; \
	done

bootloader: $(BUILD_PATH)$(FLOPPY)
	qemu-system-i386 -monitor stdio -fda $<

$(BUILD_PATH)$(FLOPPY): all
	cat $(STAGE1_BIN) $(STAGE2_BIN) /dev/zero | dd of=$@ bs=512 count=2880

clean:
	for I in $(SUBDIRS);			\
	do					\
		$(MAKE) -C $$I $@ || exit 1;	\
	done
	$(RM) -R $(BUILD_PATH)/*

distclean:
	for I in $(SUBDIRS);			\
	do					\
		$(MAKE) -C $$I $@ || exit 1;	\
	done
	$(RM) -R build-* Makefile.rules

boot: kernel 
	$(QEMU) -monitor stdio -kernel $(KERNEL_IMG)

Makefile.rules:
	./configure

# EOF
