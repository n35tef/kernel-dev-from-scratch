#ifndef KERNEL_H
#define KERNEL_H

#define VGA_WIDTH 80
#define VGA_HEIGHT 20

#define MYOS_MAX_PATH 100

#define WHITE 15
#define CYAN 3

void kernel_main();
void kprint(const char *str);

#define ERROR(value) (void*)(value)
#define ERROR_I(value) (int)(value)
#define IS_ERR(value) (ERROR_I(value) < 0)

#endif

