#include <stdint.h>
#include <stddef.h>
#include "kernel.h"
#include "kheap.h"
#include "idt.h"
#include "myos_string.h"
#include "io.h"
#include "paging.h"
#include "disk.h"
#include "pparser.h"
#include "streamer.h"
#include "file.h"
#include "gdt.h"
#include "config.h"
#include "memory.h"
#include "tss.h"
#include "task.h"
#include "process.h"
#include "status.h"
#include "isr80h.h"
#include "keyboard.h"


uint16_t *video_mem = 0;
int terminal_row = 0;
int terminal_col = 0;

extern void enable_interrupts();
extern void disable_interrupts();

uint16_t terminal_make_char(char c, char colour)
{
  return (colour << 8) | c;
}

void terminal_putchar(char c, char colour, int x, int y)
{
  video_mem[(y * VGA_WIDTH) + x] = terminal_make_char(c, colour);
}

void terminal_backspace()
{
  if (terminal_row == 0 && terminal_col == 0)
    return;
  if (terminal_col == 0) {
    terminal_row -= 1;
    terminal_col = VGA_WIDTH;
  }
  terminal_col -= 1;
  terminal_writechar(' ', 15);
  terminal_col -= 1;
}

void terminal_writechar(char c, char colour)
{
  if (c == '\n') {
    terminal_row += 1;
    terminal_col = 0;
    return;
  }
  if (c == 0x08) {
    terminal_backspace();
    return;
  }
  terminal_putchar(c, colour, terminal_col, terminal_row);
  terminal_col++;
  if (terminal_col >= VGA_WIDTH) {
    terminal_row += 1;
    terminal_col = 0;
  }
}

void kprint(const char *str)
{
  size_t len = strlen(str);
  for (int i=0; i<len; ++i) {
    terminal_writechar(str[i], WHITE);
  }
}

void terminal_init()
{
  video_mem = (uint16_t *)(0xb8000);
  terminal_row = 0;
  terminal_col = 0;

  for (int y = 0; y < VGA_HEIGHT; y++) {
    for (int x = 0; x < VGA_WIDTH; x++) {
      video_mem[(y*VGA_WIDTH)+x] = terminal_make_char(' ', 0);
    }
  }
}

// extern void divzero_problem();
// extern void call_int();
// extern void clear_int();

static struct paging_4gb_chunk *kernel_chunk = 0;

void panic(const char *msg)
{
  kprint(msg);
  while(1) ;
}

void kernel_page()
{
  kernel_registers();
  paging_switch(kernel_chunk);
}

struct tss tss;
struct gdt gdt_real[MYOS_TOTAL_GDT_SEGMENTS];
struct gdt_structured gdt_structured[MYOS_TOTAL_GDT_SEGMENTS] = {
    {.base = 0x00, .limit = 0x00, .type = 0x00}, // null segment
    {.base = 0x00, .limit = 0xffffffff, .type = 0x9a}, // kernel code segment
    {.base = 0x00, .limit = 0xffffffff, .type = 0x92}, //kernel data segment
    {.base = 0x00, .limit = 0xffffffff, .type = 0xf8}, // user code segment
    {.base = 0x00, .limit = 0xffffffff, .type = 0xf2}, // user data segment
    {.base = (uint32_t)&tss, .limit = sizeof(tss), .type = 0xe9} //TSS (task switch segment)
};

// void pic_timer_callback()
// {
//   kprint("Timer activated\n");
// }

void kernel_main()
{
  // first byte = char; second byte = color
  // e.g. char *x -> x[0] = 'A' or hex 0x41
  //                 x[1] = 1 (white color) etc.
  //
  //video_mem[0] = 0x0341; // endianness 0x4103 prints garbage
  //video_mem[1] = 0x0343;
  terminal_init();
  

  memset(gdt_real, 0, sizeof(gdt_real));
  gdt_structured_to_gdt(gdt_real, gdt_structured, MYOS_TOTAL_GDT_SEGMENTS);
  gdt_load(gdt_real, sizeof(gdt_real)-1);

  kheap_init();

  // initialize filesystems
  fs_init();

  disk_search_and_init();
  idt_init();

  // setup the tss
  memset(&tss, 0, sizeof(tss));
  // kernel stack
  tss.esp0 = 0x600000;
  tss.ss0 = KERNEL_DATA_SELECTOR;

  // load the tss
  tss_load(0x28); // 0x28 is offset in gdt_real

  kernel_chunk = \
      paging_new_4gb(PAGING_IS_WRITABLE | PAGING_IS_PRESENT | PAGING_ACCESS_FROM_ALL);
  
  paging_switch(kernel_chunk);

  // char *ptr = kzalloc(4096);
  /* paging_set(paging_4gb_chunk_get_directory(kernel_chunk), \
      (void *)0x1000, (uint32_t)ptr | PAGING_ACCESS_FROM_ALL | \
      PAGING_IS_PRESENT | PAGING_IS_WRITABLE); */

  enable_paging();

  isr80h_register_commands();

  keyboard_init();

  // idt_register_interrupt_callback(0x20, pic_timer_callback);

  struct process *process = 0;
  int res = process_load_switch("0:/blank.elf", &process);
  if (res != MYOS_ALL_OK)
    panic("Failed to load blank.bin!");
  
  // keyboard_push('A');
  command_arg_t arg;
  strcpy(arg.arg, "testing");
  arg.next = 0x00;
  process_inject_args(process, &arg);

  res = process_load_switch("0:/blank.elf", &process);
  if (res != MYOS_ALL_OK)
    panic("Failed to load blank.bin!");
  
  // keyboard_push('A');
  strcpy(arg.arg, "abc");
  arg.next = 0x00;
  process_inject_args(process, &arg);
  task_run_first_ever_task();

  while(1) ;

  // char *ptr2 = (char *)0x1000;
  // ptr2[0] = 'A';
  // ptr2[1] = 'B';
  // kprint(ptr2);
  // kprint(ptr);

  // char buf[512];
  // disk_read_sector(0, 1, buf);

  // disk_read_block(disk_get(0), 20, 4, &buf);

  //enable_interrupts();

  // struct path_root* rp = pathparser_parse("0:/bin/shell.exe", NULL);
  // if (rp) { }

  // struct disk_stream *stream = diskstreamer_new(0);
  // diskstreamer_seek(stream, 0x201);
  // unsigned char c = 0;
  // diskstreamer_recursive_read(stream, &c, 1);
  // diskstreamer_read(stream, &c, 1);
  // int fd = fopen("0:/helou.txt", "r");
  // if (fd) {
  //   // kprint("file opened\n");
  //   // char buf[16];
  //   // fseek(fd, 2, SEEK_SET);
  //   // fread(buf, 13, 1, fd);
  //   // kprint(buf);
  //   struct file_stat s;
  //   fstat(fd, &s);
  //   fclose(fd);
  //   kprint("testing");
  // }
  // while (1) ;
  // void *ptr = kmalloc(50);
  // void *ptr2 = kmalloc(5000);
  // void *ptr3 = kmalloc(5600);
  // kfree(ptr);
  // void *ptr4 = kmalloc(50);
  // if (ptr || ptr2 || ptr3 || ptr4) ;
  // call_int();
  // divzero_problem();
  // while (1) { };
  // outb(0x60, 0xff);
}
