# Makefile

include ../Makefile.rules

# Define useful function
rwildcard=$(foreach d,$(wildcard $1*),$(call rwildcard,$d/,$2) $(filter $(subst *,%,$2),$d))

# Retrieve sources files for the arch
include Makefile.all
-include Makefile.$(ARCH_GENERIC)
-include Makefile.$(ARCH)

TARGET	= $(BUILD_PATH)mikro
OBJS	= $(addprefix $(BUILD_PATH), $(SRC:.cc=.o) $(ASM:.s=.o))
DEPS	= $(addprefix $(BUILD_PATH), $(SRC:.cc=.d))

CXXFLAGS += -I$(INCLUDE_PATH) -I$(INCLUDE_PATH)/$(ARCH_GENERIC)/
LINK_SCRIPT = link/kernel-$(ARCH).lds
LDFLAGS += -T $(LINK_SCRIPT)

include ../Makefile.common
-include $(DEPS)

# EOF
