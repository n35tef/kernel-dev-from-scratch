#include "idt.h"
#include "config.h"
#include "memory.h"
#include "kernel.h"
#include "io.h"
#include "task.h"
#include "status.h"
#include "process.h"

struct idt_desc idt_descriptors[MYOS_TOTAL_INTERRUPTS];
struct idtr_desc idtr_descriptor;

static isr80h_command_p isr80h_commands[MYOS_MAX_ISR80H_COMMANDS];

extern void idt_load(struct idtr_desc *ptr);
extern void no_interrupt();
extern void isr80h_wrapper();

extern void *interrupt_pointer_table[MYOS_TOTAL_INTERRUPTS];

static interrupt_callback_fn_p interrupt_callbacks[MYOS_TOTAL_INTERRUPTS];

void no_interrupt_handler()
{
    outb(0x20, 0x20);
}

void interrupt_handler(int interrupt, struct interrupt_frame *frame)
{
    kernel_page();
    if (interrupt_callbacks[interrupt] != 0) {
        task_current_save_state(frame);
        interrupt_callbacks[interrupt](frame);
    }
    task_page();
    // ack
    outb(0x20, 0x20);
};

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

void idt_handle_exception()
{
    process_terminate(task_get_current()->process);
    task_next();

}

void idt_clock()
{
    outb(0x20, 0x20);
    task_next();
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
        idt_set(i, interrupt_pointer_table[i]);
    }
    idt_set(0, idt_divzero);
    idt_set(0x80, isr80h_wrapper);

    for (int i = 0; i < 0x20; i++)
        idt_register_interrupt_callback(i, idt_handle_exception);


    // 0x20 -> timer interrupt
    idt_register_interrupt_callback(0x20, idt_clock);
    // load the interrupt descriptor table
    idt_load(&idtr_descriptor);

}

int idt_register_interrupt_callback(int interrupt, interrupt_callback_fn_p cb)
{
    if (interrupt < 0 || interrupt >= MYOS_TOTAL_INTERRUPTS)
        return -EINVARG;
    
    interrupt_callbacks[interrupt] = cb;
    return 0;
}

void isr80h_register_command(int command_id, isr80h_command_p command)
{
    if (command_id < 0 || command_id >= MYOS_MAX_ISR80H_COMMANDS)
        panic("The command is out of bounds\n");
    if (isr80h_commands[command_id])
        panic("Overwriting an existing command\n");
    isr80h_commands[command_id] = command;
}
void *isr80h_handle_command(int command, struct interrupt_frame *frame)
{
    void *res = 0;
    if (command < 0 || command >= MYOS_MAX_ISR80H_COMMANDS)
        return 0;
    
    isr80h_command_p command_func = isr80h_commands[command];
    if (!command_func)
        return 0;

    res = command_func(frame);
    return res;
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