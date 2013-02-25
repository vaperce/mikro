# Makefile

include ../Makefile.rules

# Retrieve sources files for the arch
include Makefile.all
-include Makefile.$(ARCH_GENERIC)
-include Makefile.$(ARCH)

TARGET	= $(BUILD_PATH)mikro
OBJS	= $(addprefix $(BUILD_PATH), $(SRC:.cc=.o) $(ASM:.s=.o))
DEPS	= $(addprefix $(BUILD_PATH), $(SRC:.cc=.d))

CXXFLAGS += -I$(INCLUDE_PATH)
CXXFLAGS += -I$(INCLUDE_PATH_ARCH)
LINK_SCRIPT = link/kernel-$(ARCH).lds
LDFLAGS += -T $(LINK_SCRIPT)

include ../Makefile.common
-include $(DEPS)

# EOF
