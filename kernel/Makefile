# Makefile

include ../Makefile.rules

SRC	= main.cc multiboot.cc console/console.cc memory/gdt_manager.cc\
			multiboot_info.cc
ASM	= bootstrap/$(ARCH)/bootstrap.s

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
