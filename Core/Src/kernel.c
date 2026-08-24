#include "kernel.h"

uint32_t heap_pool[HEAP_BLOCK_NUM][HEAP_BLOCK_SIZE];
uint8_t heap_pool_used[HEAP_BLOCK_NUM] = {0x80 | (HEAP_BLOCK_NUM - 1), [HEAP_BLOCK_NUM - 1] = 0x80 | (HEAP_BLOCK_NUM - 1)};

#define WINDOW_MINW 32
#define WINDOW_MINH 8

void *heap_malloc(uint32_t size)
{
  if (size == 0)
    return 0;

  uint32_t blocks = (size - 1) / (HEAP_BLOCK_SIZE * sizeof(uint32_t)) + 1;
  if (blocks > HEAP_BLOCK_NUM)
    return 0;

  __disable_irq();
  uint8_t *p = heap_pool_used;
  while (*p < ((blocks - 1) | 0x80))
  {
    if (p >= heap_pool_used + HEAP_BLOCK_NUM)
    {
      __enable_irq();
      return 0;
    }
    p += (*p&0x7f) + 1;
  }

  if ((*p&0x7f) >= blocks) // (*p&0x7f + 1) > blocks
    p[*p&0x7f] = p[blocks] = *p - blocks; // = (*p&0x7f - blocks) | 0x80
  *p = p[blocks - 1] = blocks - 1;

  __enable_irq();
  return heap_pool[p - heap_pool_used];
}

void heap_free(void *ptr)
{
  if (ptr < (void *)heap_pool || ptr >= (void *)(heap_pool + HEAP_BLOCK_NUM * HEAP_BLOCK_SIZE * sizeof(uint32_t)))
    return;

  uint8_t idx = (uint8_t)(((uint32_t)ptr - (uint32_t)heap_pool) / (HEAP_BLOCK_SIZE * sizeof(uint32_t)));
  uint8_t *p = heap_pool_used + idx;
  __disable_irq();
  if (idx > 0 && (*(p-1) & 0x80))
    if (idx+*p+1 < HEAP_BLOCK_NUM && (p[*p+1] & 0x80))
      *(p-1-(*(p-1)&0x7f)) = p[*p+1+(p[*p+1]&0x7f)] = 2 + *p + *(p+*p+1) + (*(p-1) & 0x7f);
    else
      *(p-1-(*(p-1)&0x7f)) = p[*p] = 1 + *p + *(p-1);
  else
    if (idx+*p+1 < HEAP_BLOCK_NUM && (p[*p+1] & 0x80))
      *p = p[*p+1+(p[*p+1]&0x7f)] = 1 + *p + p[*p+1];
    else
      *p = p[*p] = *p | 0x80;
  __enable_irq();
}

task_tcb_t task_pool_tcb[MAX_TASKS];
uint32_t task_pool_stack[MAX_TASKS][TASK_STACK_SIZE];
task_tcb_t *current_task = task_pool_tcb;
volatile uint16_t key_state = 0;
uint16_t cursor_x = OLED_W / 2,  cursor_y = OLED_H / 2;
uint8_t cursor_pressed = 0;
static int16_t diff_x, diff_y;

void DWT_Init(void)
{
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
  DWT->CYCCNT = 0;
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

uint32_t SystemClock(void)
{
  return (DWT->CYCCNT) / (SystemCoreClock / 1000000);
}

void KeyRead(void)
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
  current_task = current_task->next;
}

void SysTick_Handler(void)
{
  SCB->ICSR = SCB_ICSR_PENDSVSET_Msk;
}

const uint8_t cursor[][5] = {
  {0x04, 0x04, 0x1F, 0x04, 0x04},
  {0x1B, 0x11, 0x04, 0x11, 0x1B},
  {0x0E, 0x04, 0x04, 0x04, 0x0E},
  {0x00, 0x11, 0x1F, 0x11, 0x00},
  {0x07, 0x01, 0x11, 0x10, 0x1C},
  {0x1C, 0x10, 0x11, 0x01, 0x07},
};

window_t *cursor_win;
enum cursor_t {
  CURSOR_NULL = 0,
  CURSOR_MOVE,
  CURSOR_MOVING,
  CURSOR_RESIZE_T,
  CURSOR_RESIZE_TR,
  CURSOR_RESIZE_R,
  CURSOR_RESIZE_BR,
  CURSOR_RESIZE_B,
  CURSOR_RESIZE_BL,
  CURSOR_RESIZE_L,
  CURSOR_RESIZE_TL,
} cursor_type = CURSOR_NULL;

const uint8_t cursor_type_map[] = {
  0, 0, 1, 3, 5, 2, 4, 3, 5, 2, 4,
};

void check_cursor(window_t *win)
{
  if (win->flag & WINDOW_FLAG_MINIMIZED) return;

  int16_t x, y;
  if (win->flag & WINDOW_FLAG_MAXIMIZED)
  {
    x = cursor_x - 12;
    y = cursor_y - 9;
  }
  else
  {
    x = cursor_x - win->x;
    y = cursor_y - win->y;
  }

  if (x < -2 || y < -10 || x > win->w + 1 || y > win->h + 1) return;

  if (win->flag & WINDOW_FLAG_RESIZABLE && !(win->flag & WINDOW_FLAG_MAXIMIZED))
  {
    if (y >= (int16_t)win->h - 1)
    {
      diff_y = cursor_y - win->h;
      if (x >= (int16_t)win->w - 1)
        { diff_x = cursor_x - win->w; cursor_win = win; cursor_type = CURSOR_RESIZE_BR; return; }
      if (x < 1)
        { diff_x = cursor_x + win->w; cursor_win = win; cursor_type = CURSOR_RESIZE_BL; return; }
      cursor_win = win; cursor_type = CURSOR_RESIZE_B; return;
    }
    if (y < -7)
    {
      diff_y = cursor_y + win->h;
      if (x >= (int16_t)win->w - 1)
        { diff_x = cursor_x - win->w; cursor_win = win; cursor_type = CURSOR_RESIZE_TR; return; }
      if (x < 1)
        { diff_x = cursor_x + win->w; cursor_win = win; cursor_type = CURSOR_RESIZE_TL; return; }
      cursor_win = win; cursor_type = CURSOR_RESIZE_T; return;
    }
    if (x >= (int16_t)win->w - 1)
      { diff_x = cursor_x - win->w; cursor_win = win; cursor_type = CURSOR_RESIZE_R; return; }
    if (x < 1)
      { diff_x = cursor_x + win->w; cursor_win = win; cursor_type = CURSOR_RESIZE_L; return; }
  }

  if (y < 0) { diff_y = cursor_y - win->y; diff_x = cursor_x - win->x; cursor_win = win; cursor_type = CURSOR_MOVE; return; }
  cursor_win = win;
  cursor_type = CURSOR_NULL;
}

static void Taskbar_Render(void)
{
  for (uint8_t p = 0; p < OLED_H >> 3; p++)
  {
    for (uint8_t x = 0; x < 10; x++)
      oled_buf[p][x] = 0;
    oled_buf[p][10] = 0xFF;
  }

  uint8_t idx = 0;
  uint8_t p = 0;

  while (p <= OLED_H >> 3)
  {
    while (idx < MAX_WINDOWS && !(window_mask & (1 << idx)))
      idx++;
    if (idx >= MAX_WINDOWS)
      return;

    const window_t *win = windows + idx;
    const uint8_t *icon = win->icon;
    oled_buf[p][0] = win->flag & WINDOW_FLAG_MINIMIZED ? 0 : win->z_next ? 0x1C : 0x7F;
    for (uint8_t i = 0; i < 7; i++)
      oled_buf[p][2 + i] = icon[i];
    p++;
    idx++;
  }
}

static window_t *Taskbar_Click(uint8_t y)
{
  uint8_t window_idx = y / 8 + 1;
  uint8_t idx = 0;
  while (idx < MAX_WINDOWS)
  {
    if (window_mask & (1 << idx))
      if (--window_idx == 0)
        return windows + idx;
    idx++;
  }
  return 0;
}

void system_task(void)
{
  uint8_t cursor_count = 0;
  uint8_t last_cursor_pressed = 0;
  while (1) {
    LL_GPIO_TogglePin(ERROR_STATE_GPIO_Port, ERROR_STATE_Pin);

    int8_t x = cursor_x - screen_x - 2;
    int8_t y = cursor_y - screen_y - 2;
    for (uint8_t i = MAX(0, -x); i < MIN(5, OLED_W - x); i++)
    {
      uint8_t row = cursor[cursor_type_map[cursor_type]][i];
      if (y >= 0)
        oled_buf[y >> 3][x + i] ^=  row << (y & 7);
      if ((y & 7) > 3 && y <= OLED_H - 5)
        oled_buf[(y >> 3) + 1][x + i] ^=  row >> (8 - (y & 7));
    }

    OLED_Refresh();
    OLED_Clear();

    KeyRead();

    last_cursor_pressed = cursor_pressed;
    cursor_pressed = (key_state & 256) || (key_state & 16 && key_state & 64);

    window_t *win = last_maximized_window ? last_maximized_window : window_bottom;
    if (!cursor_pressed) cursor_type = CURSOR_NULL;
    while (win)
    {
      if (!cursor_pressed && cursor_x - screen_x > 10) check_cursor(win);
      WindowRender(win);
      win = win->z_next;
    }
    Taskbar_Render();
    if (cursor_pressed && !last_cursor_pressed)
      if (cursor_x - screen_x <= 10)
      {
        window_t *taskbar_win = Taskbar_Click(cursor_y - screen_y);
        if (taskbar_win)
          if (!(taskbar_win->flag & WINDOW_FLAG_MINIMIZED) && taskbar_win->z_next == 0)
            WindowMinimize(taskbar_win);
          else
            WindowFocus(taskbar_win);
      }
      else
      {
        WindowFocus(cursor_win);
        if (cursor_type == CURSOR_MOVE && cursor_y - cursor_win->y < -1)
        {
          uint16_t x = ((cursor_win->flag & WINDOW_FLAG_MAXIMIZED ? 12 : cursor_win->x) + cursor_win->w - cursor_x) / 8;
          if (x == 0)
          {
            WindowDestroy(cursor_win);
            cursor_type = CURSOR_NULL;
          }
          else if (x == 1)
          {
            WindowMaximize(cursor_win);
            cursor_type = CURSOR_NULL;
          }
          else if (x == 2)
          {
            WindowMinimize(cursor_win);
            cursor_type = CURSOR_NULL;
          }
        }
      }

    if (key_state & (16 | 256) && cursor_count < 2)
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
    if (key_state & (16 | 256) && key_state & 0b1111010101110)
    {
      if (cursor_count == 0) cursor_count = 6;
      else if (cursor_count > 1) cursor_count --;
    }
    else cursor_count = 0;

    if (cursor_pressed && cursor_type == CURSOR_MOVE) cursor_type = CURSOR_MOVING;
    if (cursor_type != CURSOR_NULL && cursor_pressed)
    switch (cursor_type)
    {
      case CURSOR_MOVING:
        cursor_win->x = cursor_x - diff_x;
        cursor_win->y = cursor_y - diff_y;
        break;
      case CURSOR_RESIZE_T:
        cursor_win->y += cursor_win->h - MAX((int16_t)(diff_y - cursor_y), WINDOW_MINH);
        WindowResize(cursor_win, cursor_win->w, MAX((int16_t)(diff_y - cursor_y), WINDOW_MINH));
        break;
      case CURSOR_RESIZE_B:
        WindowResize(cursor_win, cursor_win->w, MAX((int16_t)(cursor_y - diff_y), WINDOW_MINH));
        break;
      case CURSOR_RESIZE_L:
        cursor_win->x += cursor_win->w - MAX((int16_t)(diff_x - cursor_x), WINDOW_MINW);
        WindowResize(cursor_win, MAX((int16_t)(diff_x - cursor_x), WINDOW_MINW), cursor_win->h);
        break;
      case CURSOR_RESIZE_R:
        WindowResize(cursor_win, MAX((int16_t)(cursor_x - diff_x), WINDOW_MINW), cursor_win->h);
        break;
      case CURSOR_RESIZE_TL:
        cursor_win->y += cursor_win->h - MAX((int16_t)(diff_y - cursor_y), WINDOW_MINH);
        cursor_win->x += cursor_win->w - MAX((int16_t)(diff_x - cursor_x), WINDOW_MINW);
        WindowResize(cursor_win, MAX((int16_t)(diff_x - cursor_x), WINDOW_MINW), MAX((int16_t)(diff_y - cursor_y), WINDOW_MINH));
        break;
      case CURSOR_RESIZE_TR:
        cursor_win->y += cursor_win->h - MAX((int16_t)(diff_y - cursor_y), WINDOW_MINH);
        WindowResize(cursor_win, MAX((int16_t)(cursor_x - diff_x), WINDOW_MINW), MAX((int16_t)(diff_y - cursor_y), WINDOW_MINH));
        break;
      case CURSOR_RESIZE_BL:
        cursor_win->x += cursor_win->w - MAX((int16_t)(diff_x - cursor_x), WINDOW_MINW);
        WindowResize(cursor_win, MAX((int16_t)(diff_x - cursor_x), WINDOW_MINW), MAX((int16_t)(cursor_y - diff_y), WINDOW_MINH));
        break;
      case CURSOR_RESIZE_BR:
        WindowResize(cursor_win, MAX((int16_t)(cursor_x - diff_x), WINDOW_MINW), MAX((int16_t)(cursor_y - diff_y), WINDOW_MINH));
        break;
      default:
        break;
    }

    if (key_state & 4096)
    {
      if (key_state & 0b111000000000 && screen_x < 0xFFFF)
      {
        cursor_x++;
        screen_x++;
      }
      if (key_state & 0b1110 && screen_x > 0)
      {
        cursor_x--;
        screen_x--;
      }
      if (key_state & 0b100010001000 && screen_y < 0xFFFF)
      {
        cursor_y++;
        screen_y++;
      }
      if (key_state & 0b1000100010 && screen_y > 0)
      {
        cursor_y--;
        screen_y--;
      }
    }

    next_task();
  }
}

void OsInit(void)
{
  DWT_Init();
  NVIC_SetPriority(PendSV_IRQn, 0xFF);

  task_stack_init(task_pool_tcb, system_task, task_pool_stack[0]);
  task_pool_tcb->next = task_pool_tcb;
}

void OsStart(void)
{
  __set_PSP((uint32_t)(task_pool_tcb->sp));

  SysTick_Config(SystemCoreClock / 1000 * TIME_SLICE);

  __enable_irq();

  __set_CONTROL(0x02);

  __ISB();

  system_task();

  while (1);
}