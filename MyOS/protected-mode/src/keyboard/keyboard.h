#ifndef KEYBOARD_H
#define KEYBOARD_H

#include "process.h"

#define KEYBOARD_CAPSLOCK_ON 1
#define KEYBOARD_CAPSLOCK_OFF 0

typedef int (*keyboard_init_fn_p)();

struct keyboard
{
    char name[20];
    struct keyboard *next;
    keyboard_init_fn_p init;
    int capslock_state;
};

void keyboard_init();
int keyboard_insert(struct keyboard *keyboard);
void keyboard_backspace(struct process *process);
int keyboard_get_capslock(struct keyboard *kb);
void keyboard_set_capslock(struct keyboard *kb, int state);
void keyboard_push(char c);
char keyboard_pop();

#endif