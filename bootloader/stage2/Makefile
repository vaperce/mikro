# Makefile

include ../../Makefile.rules
include Makefile.sources

TARGET = stage2.bin
OBJS	= $(addprefix $(BUILD_PATH), $(SRC:.c=.o))

LDFLAGS += -T stage2.lds --oformat binary 

all: $(BUILD_PATH)$(TARGET)

$(BUILD_PATH)$(TARGET): $(OBJS)
	$(LD) $(LDFLAGS) -o $@ $^ 

$(BUILD_PATH)%.o: %.c 
	@$(MKDIR) -p $(@D) 
	$(CC) $(CFLAGS) -MMD -c $< -o $@

boot: all

