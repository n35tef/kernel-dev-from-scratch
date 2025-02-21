BIN := bin
BUILD := build
SRC := src

ifeq ($(verbose),1)
	VERBOSE :=
	DEVNULL :=
else
	VERBOSE:= @
	DEVNULL:= > /dev/null 2>&1
endif

DIRS := . idt io memory memory/heap memory/paging disk myos_string fs fs/fat \
		gdt task isr80h keyboard loader/formats

FLAGS := -ggdb3 -ffreestanding -falign-jumps -falign-functions -falign-labels \
				-falign-loops -fstrength-reduce -fomit-frame-pointer \
				-finline-functions -Wno-unused-function -fno-builtin \
				-Werror -Wno-unused-label -Wno-cpp -Wno-unused-parameter \
				-nostdlib -nostartfiles -nodefaultlibs -Wall -O0

SRCDIRS := $(foreach dir, $(DIRS), $(addprefix $(SRC)/, $(dir)))
OBJDIRS := $(foreach dir, $(DIRS), $(addprefix $(BUILD)/, $(dir)))
INCLUDES := $(foreach dir, $(SRCDIRS), $(addprefix -I, $(dir)))

ASM_SRCS := $(foreach dir, $(SRCDIRS), $(wildcard $(dir)/*.asm))
ASM_OBJS := $(subst $(SRC),$(BUILD), $(ASM_SRCS:.asm=.asm.o))

C_SRCS := $(foreach dir, $(SRCDIRS), $(wildcard $(dir)/*.c))
C_OBJS := $(subst $(SRC),$(BUILD),$(C_SRCS:.c=.o))

define generateRulesC
$(1)/%.o: $(2)/%.c
	@echo Building $$@
	$$(VERBOSE)i686-elf-gcc $$(FLAGS) $$(INCLUDES) -c $$< -o $$@
endef
define generateRulesAsm
$(1)/%.asm.o: $(2)/%.asm
	@echo Building $$@
	$$(VERBOSE)nasm -f elf -g $$< -o $$@
endef

.PHONY: all clean dirs user_programs programs_clean

./bin/kernel.bin: $(C_OBJS) $(ASM_OBJS)
	@echo Building $@
	$(VERBOSE)i686-elf-ld -g -relocatable $^ -o ./build/kernelfull.o
	$(VERBOSE)i686-elf-gcc $(FLAGS) -T ./src/linker.ld -o ./bin/kernel.bin \
			-ffreestanding -O0 -nostdlib ./build/kernelfull.o

./bin/boot.bin : ./src/boot/boot.asm
	@echo Building $@
	$(VERBOSE)nasm -f bin ./src/boot/boot.asm -o ./bin/boot.bin

all: dirs ./bin/boot.bin ./bin/kernel.bin user_programs
	rm -rf .bin/os.bin
	dd if=./bin/boot.bin >> ./bin/os.bin
	dd if=./bin/kernel.bin >> ./bin/os.bin
	dd if=/dev/zero bs=1048576 count=16 >> ./bin/os.bin
	sudo mount -t vfat ./bin/os.bin /mnt/d/
	# copy a file over
	sudo cp ./helou.txt /mnt/d
	sudo cp ./programs/blank/build/blank.elf /mnt/d
	sudo cp ./programs/shell/build/shell.elf /mnt/d
	sudo umount /mnt/d
	@echo Done.

dirs:
	@echo "Creating build dirs"
	$(VERBOSE)mkdir -p $(OBJDIRS)

user_programs:
	$(VERBOSE)cd ./programs/stdlib && $(MAKE) all $(DEVNULL)
	$(VERBOSE)cd ./programs/blank && $(MAKE) all $(DEVNULL)
	$(VERBOSE)cd ./programs/shell && $(MAKE) all $(DEVNULL)

programs_clean:
	$(VERBOSE)cd ./programs/stdlib && $(MAKE) clean $(DEVNULL)
	$(VERBOSE)cd ./programs/blank && $(MAKE) clean $(DEVNULL)
	$(VERBOSE)cd ./programs/shell && $(MAKE) clean $(DEVNULL)

clean: programs_clean
	$(VERBOSE)rm -rf ./bin/*.bin
	$(VERBOSE)rm -rf $(BUILD)

$(foreach dir,$(DIRS),$(eval \
		$(call generateRulesC, \
				$(addprefix $(BUILD)/, $(dir)), $(addprefix $(SRC)/, $(dir)))))

$(foreach dir,$(DIRS),$(eval \
		$(call generateRulesAsm, \
				$(addprefix $(BUILD)/, $(dir)), $(addprefix $(SRC)/, $(dir)))))