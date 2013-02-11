# Makefile

include ../../../Makefile.rules
include Makefile.sources

TARGET = stage1.bin
OBJS	= $(addprefix $(BUILD_PATH), $(SRC:.s=.o))

LDFLAGS += -Ttext 0x7c00 --oformat binary

.PHONY: boot bochs

all: $(BUILD_PATH)$(TARGET)

$(BUILD_PATH)$(TARGET): $(OBJS)
	$(LD) $(LDFLAGS) -o $@ $<

$(BUILD_PATH)%.o: %.s
	@$(MKDIR) -p $(@D) 
	$(AS) $(ASFLAGS) -o $@ $<

clean:

distclean: clean

# EOF
