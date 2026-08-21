#include "sys.h"

task_tcb_t task_pool_tcb[MAX_TASKS];
uint32_t task_pool_stack[MAX_TASKS][TASK_STACK_SIZE];
task_tcb_t *current_task = task_pool_tcb;
volatile uint16_t key_state = 0;
uint16_t cursor_x = OLED_W / 2,  cursor_y = OLED_H / 2;

void Key_Read(void)
{
  const static uint32_t key_map_r[4] = {KEY_R1_Pin, KEY_R2_Pin, KEY_R3_Pin, KEY_R4_Pin};
  const uint32_t all_rows = KEY_R1_Pin | KEY_R2_Pin | KEY_R3_Pin | KEY_R4_Pin;
  const uint32_t all_cols = KEY_C1_Pin | KEY_C2_Pin | KEY_C3_Pin | KEY_C4_Pin;

  uint16_t key_new = 0;
  for (uint8_t r = 0; r < 4; r++) {
    LL_GPIO_ResetOutputPin(KEY_R1_GPIO_Port, all_rows);
    LL_GPIO_SetOutputPin(KEY_R1_GPIO_Port, all_rows & ~key_map_r[r]);
    for (volatile uint32_t t = 0; t < 100; t++);
    key_new |= ((~(KEY_C1_GPIO_Port->IDR) & (all_cols >> GPIO_PIN_MASK_POS)) >> 4 << (r << 2));
  }
  LL_GPIO_ResetOutputPin(KEY_R1_GPIO_Port, all_rows);
  key_state = key_new;
}

void task_exit(void)
{
  task_tcb_t *prev = task_pool_tcb;
  while (prev->next != current_task)
    prev = prev->next;

  prev->next = current_task->next;

  SCB->ICSR = SCB_ICSR_PENDSVSET_Msk;

  while (1);
}

void task_stack_init(task_tcb_t *tcb, void (*func)(void), uint32_t *stack)
{
  stack[TASK_STACK_SIZE - 1] = 0x01000000;          // xPSR
  stack[TASK_STACK_SIZE - 2] = (uint32_t)func;      // PC
  stack[TASK_STACK_SIZE - 3] = (uint32_t)task_exit; // LR
  stack[TASK_STACK_SIZE - 4] = 0; // R12
  stack[TASK_STACK_SIZE - 5] = 0; // R3
  stack[TASK_STACK_SIZE - 6] = 0; // R2
  stack[TASK_STACK_SIZE - 7] = 0; // R1
  stack[TASK_STACK_SIZE - 8] = 0; // R0

  // R11, R10, R9, R8, R7, R6, R5, R4
  for(int i = TASK_STACK_SIZE - 9; i >= TASK_STACK_SIZE - 16; i--) {
    stack[i] = 0;
  }

  tcb->sp = stack + TASK_STACK_SIZE - 16;
  tcb->task_func = func;
  // tcb->time_slice = TIME_SLICE;
}

task_tcb_t *new_task(void (*func)(void))
{
  task_tcb_t *tcb = task_pool_tcb;
  uint8_t idx = 0;
  while (tcb->next == task_pool_tcb + ++idx)
    tcb = tcb->next;

  if (idx >= MAX_TASKS) return 0;

  task_stack_init(tcb + 1, func, task_pool_stack[idx]);

  (tcb + 1)->next = tcb->next;
  tcb->next = tcb + 1;

  return tcb;
}

void task_switch(void)
{
  // current_task->time_slice = TIME_SLICE;
  current_task = current_task->next;
}

void SysTick_Handler(void)
{
  // if (--current_task->time_slice == 0)
  SCB->ICSR = SCB_ICSR_PENDSVSET_Msk;
}

const uint8_t cursor[][5] = {
  {0x04, 0x04, 0x1F, 0x04, 0x04}
};

void system_task(void)
{
  while (1) {
    int8_t x = cursor_x - screen_x - 2;
    int8_t y = cursor_y - screen_y - 2;
    for (uint8_t i = MAX(0, -x); i < MIN(5, OLED_W - x); i++)
    {
      uint8_t row = cursor[0][i];
      if (y >= 0)
        oled_buf[y >> 3][x + i] ^=  row << (y & 7);
      if ((y & 7) > 3 && y <= OLED_H - 5)
        oled_buf[(y >> 3) + 1][x + i] ^=  row >> (8 - (y & 7));
    }

    OLED_Refresh();
    OLED_Clear();
    OLED_DrawInt(2, 2, (SysTick->LOAD - SysTick->VAL) / (SystemCoreClock / 1000));

    Key_Read();
    if (key_state & 16)
    {
      if (key_state & 0b111000000000 && cursor_x < 0xFFFF)
      {
        cursor_x++;
        if (cursor_x >= screen_x + OLED_W)
          screen_x = cursor_x - OLED_W + 1;
      }
      if (key_state & 0b1110 && cursor_x > 0)
      {
        cursor_x--;
        if (cursor_x < screen_x)
          screen_x = cursor_x;
      }
      if (key_state & 0b100010001000 && cursor_y < 0xFFFF)
      {
        cursor_y++;
        if (cursor_y >= screen_y + OLED_H)
          screen_y = cursor_y - OLED_H + 1;
      }
      if (key_state & 0b1000100010 && cursor_y > 0)
      {
        cursor_y--;
        if (cursor_y < screen_y)
          screen_y = cursor_y;
      }
    }

    window_t *win = window_bottom;
    while (win)
    {
      window_render(win);
      win = win->z_next;
    }

    next_task();
  }
}

void start_scheduler(void)
{
  __set_PSP((uint32_t)(task_pool_tcb->sp));

  SysTick_Config(SystemCoreClock / 1000 * TIME_SLICE);

  __enable_irq();

  __set_CONTROL(0x02);

  __ISB();

  system_task();

  while (1);
}