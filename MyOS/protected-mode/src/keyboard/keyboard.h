#ifndef KEYBOARD_H
#define KEYBOARD_H

#include "process.h"

typedef int (*keyboard_init_fn_p)();

struct keyboard
{
    char name[20];
    struct keyboard *next;
    keyboard_init_fn_p init;
};

void keyboard_init();
int keyboard_insert(struct keyboard *keyboard);
void keyboard_backspace(struct process *process);
void keyboard_push(char c);
char keyboard_pop();

#endif