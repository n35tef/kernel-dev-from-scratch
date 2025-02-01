#ifndef IDT_H
#define IDT_H

#include <stdint.h>

struct idt_desc
{
    uint16_t offset_1; // offset bits 0 - 15
    uint16_t selector; // Selector thats in our GDT
    uint8_t ist;      // bits 0..2 holds Interrupt Stack Table offset, others zero.
    uint8_t type_attr; // descriptor type and attr
    uint16_t offset_2; // offset bits 16-31
} __attribute__((packed));

struct idtr_desc
{
    uint16_t limit; // size of descriptor table -1
    uint32_t base; // base addr of the start of idt
} __attribute__((packed));

void idt_init();
void enable_interrupts();
void disable_interrupts();

#endif