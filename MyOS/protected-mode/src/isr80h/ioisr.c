#include "ioisr.h"
#include "task.h"
#include "kernel.h"

void *isr80h_command1_print(struct interrupt_frame *frame)
{
    void *user_space_msg_buffer = task_get_stack_item(task_get_current(), 0);
    char buf[1024];
    copy_string_from_task(task_get_current(), user_space_msg_buffer, buf, sizeof(buf));

    kprint(buf);
    return 0;
}