FILES=./build/shell.o
INCLUDES=-I../stdlib/src/ -I./
LIBS=../stdlib/stdlib.elf
FLAGS=-ggdb3 -nostdlib

all: $(FILES)
	i686-elf-gcc -g -T ./linker.ld -o ./build/shell.elf $(INCLUDES) -ffreestanding -O0 -nostdlib \
	-fpic $(FLAGS) $(FILES) $(LIBS)

./build/shell.o: ./src/shell.c
	i686-elf-gcc $(INCLUDES) $(FLAGS) -std=gnu99 -c ./src/shell.c -o ./build/shell.o

clean:
	rm -rf ./build/*