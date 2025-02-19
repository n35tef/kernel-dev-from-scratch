#include "isrheap.h"
#include "task.h"
#include "process.h"
#include <stddef.h>

void *isr80h_command4_malloc(struct interrupt_frame *frame)
{
    size_t size = (int)task_get_stack_item(task_get_current(), 0);
    return process_malloc(task_get_current()->process, size);
}

void *isr80h_command5_free(struct interrupt_frame *frame)
{
    void *ptr = task_get_stack_item(task_get_current(), 0);
    process_free(task_get_current()->process, ptr);
    return 0;
}