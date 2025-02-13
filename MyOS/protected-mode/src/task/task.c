#include "task.h"
#include "kernel.h"
#include "status.h"
#include "memory.h"
#include "kheap.h"
#include "process.h"

// Current running task
struct task *current_task = 0;

// Task list
struct task *head = 0;
struct task *tail = 0;

struct task *task_get_current()
{
    return current_task;
}

struct task *task_get_next()
{
    if (!current_task->next)
        return head;
    return current_task->next;
}

static void task_list_remove(struct task *task)
{
    if (task->prev)
        task->prev->next = task->next;
    if (task == head)
        head = task->next;
    if (task == tail)
        tail = task->prev;
    if (task == current_task)
        current_task = task_get_next();
}

void task_free(struct task *task)
{
    paging_free_4gb(task->page_directory);
    task_list_remove(task);
    kfree(task);
}

int task_switch(struct task *task)
{
    current_task = task;
    paging_switch(task->page_directory->directory_entry);
    return 0;
}

int task_page()
{
    user_registers();
    task_switch(current_task);
    return 0;
}

void task_run_first_ever_task()
{
    if (!current_task)
        panic("task_run_first_ever_task(): No current task exists!\n");
    task_switch(head);
    task_return(&head->registers);
}

int task_init(struct task *task, struct process *process)
{
    memset(task, 0, sizeof(struct task));
    // map entire 4gb address space
    task->page_directory = paging_new_4gb(PAGING_IS_PRESENT | PAGING_ACCESS_FROM_ALL);
    if (!task->page_directory)
        return -EIO;
    task->registers.ip = MYOS_PGM_VIRT_ADDR;
    task->registers.ss = USER_DATA_SEGMENT;
    task->registers.cs = USER_CODE_SEGMENT;
    task->registers.esp = MYOS_PROGRAM_VIRT_STACK_ADDR_START;

    task->process = process;

    return 0;
}

struct task *task_new(struct process *process)
{
    int res = 0;
    struct task *task = kzalloc(sizeof(struct task));
    if (!task)
        return NULL;
    res = task_init(task, process);
    if (res != MYOS_ALL_OK) {
        task_free(task);
        return NULL;
    }
    if (head == 0) {
        head = task;
        tail = task;
    }
    else {
        tail->next = task;
        task->prev = tail;
        tail = task;
    }
    current_task = task;
    return task;
}