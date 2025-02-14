#ifndef KERNEL_H
#define KERNEL_H

#define VGA_WIDTH 80
#define VGA_HEIGHT 20

#define WHITE 15
#define CYAN 3

void kernel_main();
void kprint(const char *str);
void panic(const char *msg);
void kernel_page();
void kernel_registers();
void terminal_writechar(char c, char colour);

#endif

