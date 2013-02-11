# Makefile

include ../Makefile.rules

SUBDIRS = ./stage1/ ./stage2/

all:
	for I in $(SUBDIRS);			\
	do					\
		$(MAKE) -C $$I BUILD_PATH=../$(BUILD_PATH)$$I || exit 1; \
	done

clean:

distclean: clean

#EOF
