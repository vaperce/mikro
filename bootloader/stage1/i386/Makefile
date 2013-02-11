# Makefile

include ../../../Makefile.rules
include Makefile.sources

TARGET = $(BUILD_PATH)stage1.bin
OBJS	= $(addprefix $(BUILD_PATH), $(SRC:.s=.o))

LDFLAGS += -Ttext 0x7c00 --oformat binary

include ../../../Makefile.common

# EOF
