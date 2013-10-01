# Makefile

include Makefile.rules

# Define useful function
rwildcard=$(foreach d,$(wildcard $1*),$(call rwildcard,$d/,$2) $(filter $(subst *,%,$2),$d))

# Retrieve all sources files
SOURCES_CPP = $(call rwildcard, , *.cc)
SOURCES_ASM = $(call rwildcard, , *.s)

ARCH_TO_EXCLUDE = $(addsuffix /%, $(patsubst $(ARCH_GENERIC), , $(patsubst $(ARCH), , $(ARCH_LIST))))
SRC += $(filter-out $(ARCH_TO_EXCLUDE), $(SOURCES_CPP))
ASM += $(filter-out $(ARCH_TO_EXCLUDE), $(SOURCES_ASM))

# Add specific rules
-include Makefile.$(ARCH)
-include Makefile.$(ARCH_GENERIC)

TARGET	= $(BUILD_PATH)mikro
OBJS	= $(addprefix $(BUILD_PATH), $(SRC:.cc=.o) $(ASM:.s=.o))
DEPS	= $(addprefix $(BUILD_PATH), $(SRC:.cc=.d))

INCLUDE_FLAGS += -I$(INCLUDE_PATH) -I$(INCLUDE_PATH)$(ARCH_GENERIC)/
INCLUDE_FLAGS +=  -I$(INCLUDE_PATH)$(ARCH)/

CXXFLAGS +=  $(INCLUDE_FLAGS)
CPPFLAGS += $(INCLUDE_FLAGS)

LINK_SCRIPT = link/kernel-$(ARCH).ld
LDFLAGS += -T $(LINK_SCRIPT)

all: $(TARGET)

include $(MK)Makefile.common
-include $(DEPS)

# EOF
