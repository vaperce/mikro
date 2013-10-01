# Makefile

include Makefile.rules

SRC = stage1.s

TARGET = $(BUILD_PATH)stage1.bin
OBJS	= $(addprefix $(BUILD_PATH), $(SRC:.s=.o))

LDFLAGS += -Ttext 0x7c00 --oformat binary

all: $(TARGET)

include $(MK)Makefile.common

# EOF
