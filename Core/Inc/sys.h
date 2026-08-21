#ifndef __SYS_H
#define __SYS_H

#include "main.h"
#include "mem.h"
#include "window.h"
#include "oled.h"

typedef struct task_tcb {
  uint32_t *sp;             // 任务栈指针
//uint32_t time_slice;      // 剩余时间片
  void (*task_func)(void);  // 任务函数指针
  struct task_tcb *next;    // 下一个任务指针
} task_tcb_t;

#define TASK_STACK_SIZE 128  // 任务栈大小/字
#define TIME_SLICE      50   // 轮转时间片/ms
#define MAX_TASKS       16   // 最大任务数

static inline void next_task()
{
  SysTick->VAL = SysTick->LOAD;
  SCB->ICSR = SCB_ICSR_PENDSVSET_Msk;
}

void Key_Read(void);
void task_exit(void);
void task_stack_init(task_tcb_t *tcb, void (*func)(void), uint32_t *stack);
task_tcb_t *new_task(void (*func)(void));
void task_switch(void);
void SysTick_Handler(void);
void system_task(void);
void start_scheduler(void);

extern volatile uint16_t key_state;
extern uint32_t task_pool_stack[MAX_TASKS][TASK_STACK_SIZE];
extern task_tcb_t task_pool_tcb[MAX_TASKS];
extern task_tcb_t *current_task;
extern uint16_t cursor_x, cursor_y;

#endif