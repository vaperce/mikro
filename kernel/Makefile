# Makefile

include ../Makefile.rules
include Makefile.sources

TARGET	= $(KERNEL_NAME)
OBJS	= $(addprefix $(BUILD_PATH), $(SRC:.cc=.o) $(ASM:.S=.o))

LINK_SCRIPT = link/kernel-$(ARCH).lds
LDFLAGS += -T $(LINK_SCRIPT)

.PHONY: clean distclean

all: $(BUILD_PATH)$(TARGET)

$(BUILD_PATH)$(TARGET): $(OBJS)
	$(LD) $(LDFLAGS) -o $@ $^ 

$(BUILD_PATH)%.o: %.cc 
	@$(MKDIR) -p $(@D) 
	$(CXX) $(CXXFLAGS) -MMD -c $< -o $@

$(BUILD_PATH)%.o: %.S
	@$(MKDIR) -p $(@D) 
	$(CXX) $(CXXFLAGS) -MMD -c $< -o $@

clean:

distclean: clean

# EOF
