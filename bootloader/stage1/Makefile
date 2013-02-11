# Makefile

include ../../Makefile.rules

SUBDIRS = ./$(ARCH)/

all:
	for I in $(SUBDIRS);			\
	do					\
		$(MAKE) -C $$I BUILD_PATH=../$(BUILD_PATH)$$I || exit 1; \
	done

