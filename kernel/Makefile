# Makefile

include ../Makefile.rules

# Define useful function
rwildcard=$(foreach d,$(wildcard $1*),$(call rwildcard,$d/,$2) $(filter $(subst *,%,$2),$d))

# Retrieve all sources files
SOURCES_CPP = $(call rwildcard, , *.cc)
SOURCES_ASM = $(call rwildcard, , *.s)

# Retrieve sources files for the current arch
SRC += $(filter $(ARCH)/%, $(SOURCES_CPP))
ASM += $(filter $(ARCH)/%, $(SOURCES_ASM))
SRC += $(filter $(ARCH_GENERIC)/%, $(SOURCES_CPP))
ASM += $(filter $(ARCH_GENERIC)/%, $(SOURCES_ASM))

# Retrieve common sources files
# Not very elegant..
SRC += $(filter-out $(ARCH_LIST), $(SOURCES_CPP))

# Add specific rules
-include Makefile.$(ARCH)
-include Makefile.$(ARCH_GENERIC)

TARGET	= $(BUILD_PATH)mikro
OBJS	= $(addprefix $(BUILD_PATH), $(SRC:.cc=.o) $(ASM:.s=.o))
DEPS	= $(addprefix $(BUILD_PATH), $(SRC:.cc=.d))

CXXFLAGS += -I$(INCLUDE_PATH) -I$(INCLUDE_PATH)/$(ARCH_GENERIC)/
LINK_SCRIPT = link/kernel-$(ARCH).lds
LDFLAGS += -T $(LINK_SCRIPT)

include ../Makefile.common
-include $(DEPS)

# EOF
