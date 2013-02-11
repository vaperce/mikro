# Makefile

include ../../Makefile.rules
include Makefile.sources

TARGET = $(BUILD_PATH)stage2.bin
OBJS	= $(addprefix $(BUILD_PATH), $(SRC:.c=.o))
DEPS	= $(addprefix $(BUILD_PATH), $(SRC:.c=.d))

LDFLAGS += -T stage2.lds --oformat binary 

include ../../Makefile.common
-include $(DEPS)

# EOF
