FILES=./build/blank.o
INCLUDES=-I../stdlib/src/ -I./
LIBS=../stdlib/stdlib.elf
FLAGS := -ggdb3 -ffreestanding -falign-jumps -falign-functions -falign-labels \
				-falign-loops -fstrength-reduce -fomit-frame-pointer \
				-finline-functions -Wno-unused-function -fno-builtin \
				-Werror -Wno-unused-label -Wno-cpp -Wno-unused-parameter \
				-nostdlib -nostartfiles -nodefaultlibs -Wall -O0 -Iinc

all: $(FILES)
	i686-elf-gcc -g -T ./linker.ld -o ./build/blank.elf $(INCLUDES) -ffreestanding -O0 -nostdlib \
	-fpic $(FLAGS) $(FILES) $(LIBS)

./build/blank.o: ./blank.c
	i686-elf-gcc $(INCLUDES) $(FLAGS) -std=gnu99 -c ./blank.c -o ./build/blank.o

clean:
	rm -rf ./build/*