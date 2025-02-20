#include <stdint.h>
#include "keyboard.h"
#include "classic.h"
#include "io.h"
#include "kernel.h"
#include "idt.h"

#define CLASSIC_KEYBOARD_CAPSLOCK 0x3a

static uint8_t keyboard_scan_set_one[] = {
    0x00, 0x1b, '1', '2', '3', '4', '5', '6', 
    '7', '8', '9', '0', '-', '=', 0x08, '\t', 
    'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O',
    'P', '[', ']', 0x0d, 0x00, 'A', 'S', 'D', 'F',
    'G', 'H', 'J', 'K', 'L', ';', '\'', '`', 0x00,
    '\\', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', ',', 
    '.', '/', 0x00, '*', 0x00, 0x20, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    '7', '8', '9', '-', '4', '5', '6', '+', '1', '2',
    '3', '0', '.'
};

int classic_keyboard_init();
void classic_keyboard_handle_interrupt();

struct keyboard classic_keyboard = {
    .name = {"PS2"},
    .init = classic_keyboard_init
};

int classic_keyboard_init()
{
    // osdev.org 8042 ps2 controller
    idt_register_interrupt_callback(ISR_KEYBOARD_INTERRUPT, \
            classic_keyboard_handle_interrupt);
    keyboard_set_capslock(&classic_keyboard, KEYBOARD_CAPSLOCK_OFF);

    outb(PS2_PORT, PS2_COMMAND_ENABLE_FIRST_PORT);
    return 0;
}

uint8_t classic_keyboard_scancode_to_char(uint8_t scancode)
{
    size_t size_of_keyboard_set_one = sizeof(keyboard_scan_set_one) / sizeof(uint8_t);
    if (scancode > size_of_keyboard_set_one)
        return 0;
    char c = keyboard_scan_set_one[scancode];
    if (keyboard_get_capslock(&classic_keyboard) == KEYBOARD_CAPSLOCK_OFF) {
        if (c >= 'A' && c <= 'Z')
            c += 32;
    }
    return c;
}

void classic_keyboard_handle_interrupt()
{
    kernel_page();
    uint8_t scancode = 0;
    // osdev 0x60 port - ps2 controller
    scancode = insb(KEYBOARD_INPUT_PORT);
    insb(KEYBOARD_INPUT_PORT); // ignore one byte sent after scancode
    if (scancode & CLASSIC_KEYBOARD_KEY_RELEASED) // only handle key press
        return;
    if (scancode == CLASSIC_KEYBOARD_CAPSLOCK)
        keyboard_set_capslock(&classic_keyboard, !classic_keyboard.capslock_state);
    uint8_t c = classic_keyboard_scancode_to_char(scancode);
    if (c != 0) {
        keyboard_push(c);
    }
    task_page();

}

struct keyboard *classic_init()
{
    return &classic_keyboard;
}