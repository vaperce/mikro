# Makefile

include Makefile.rules

KERNEL_NAME = mikro
KERNEL_PATH	= ./kernel/
BUILD_PATH = ./build-$(ARCH)/
KERNEL_IMG 	= $(BUILD_PATH)$(KERNEL_NAME)

SUBDIRS		= $(KERNEL_PATH)

export KERNEL_NAME

.PHONY: kernel clean distclean boot

all: kernel

kernel:
	@$(MKDIR) -p $(BUILD_PATH) 
	$(MAKE) -C $(KERNEL_PATH) BUILD_PATH=../$(BUILD_PATH)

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
	$(QEMU) -kernel $(KERNEL_IMG) &

Makefile.rules:
	./configure

# EOF
