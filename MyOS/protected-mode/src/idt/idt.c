#include "idt.h"
#include "config.h"
#include "memory.h"
#include "kernel.h"
#include "io.h"
#include "task.h"


struct idt_desc idt_descriptors[MYOS_TOTAL_INTERRUPTS];
struct idtr_desc idtr_descriptor;

extern void idt_load(struct idtr_desc *ptr);
extern void int21h();
extern void no_interrupt();

void int21h_handler()
{
    kprint("Keyboard pressed\n");
    outb(0x20, 0x20);
}

void no_interrupt_handler()
{
    outb(0x20, 0x20);
}

void idt_divzero()
{
    kprint("\nDivide by zero error!\n");
}

void idt_call_int() {
    kprint("\nint handler called\n");
}

void idt_set(int interrupt_no, void *addr)
{
    struct idt_desc * desc = &idt_descriptors[interrupt_no];
    desc->offset_1 = (uint32_t) addr & 0x0000ffff;
    desc->selector = KERNEL_CODE_SELECTOR;
    desc->ist = 0x00;
    // wiki.osdev.org/interrupt_descriptor_table
    desc->type_attr = 0xEE;
    desc->offset_2 = (uint32_t) addr >> 16;
}

void idt_init()
{
    memset(idt_descriptors, 0, sizeof(idt_descriptors));
    idtr_descriptor.limit = sizeof(idt_descriptors) - 1;
    idtr_descriptor.base = (uint32_t)idt_descriptors;

    // set these before load !
    //idt_set(0, idt_divzero);
    //idt_set(32, idt_call);
    for (int i=0; i< MYOS_TOTAL_INTERRUPTS; ++i) {
        idt_set(i, no_interrupt);
    }
    idt_set(0, idt_divzero);
    idt_set(0x21, int21h);
    // load the interrupt descriptor table
    idt_load(&idtr_descriptor);

}

void isr80h_handle_command(int command, struct interrupt_frame *frame)
{
    
}

void *isr80h_handler(int command, struct interrupt_frame *frame)
{
    void *res = 0;
    kernel_page();
    task_current_save_state(frame);
    res = isr80h_handle_command(command, frame);
    task_page();

    return res;
}