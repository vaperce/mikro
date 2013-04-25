# Makefile

include ../../../Makefile.rules

SRC = logger.c entry.c utils.c ata_pio_48.c abort.c mbr.c ext2.c \
			multiboot_info.c elf_loader.c allocator.c memory_map.c

TARGET = $(BUILD_PATH)stage2.bin
OBJS	= $(addprefix $(BUILD_PATH), $(SRC:.c=.o))
DEPS	= $(addprefix $(BUILD_PATH), $(SRC:.c=.d))

CFLAGS += -I$(INCLUDE_PATH)
LDFLAGS += -T stage2.lds --oformat binary 

include ../../../Makefile.common
-include $(DEPS)

# EOF
