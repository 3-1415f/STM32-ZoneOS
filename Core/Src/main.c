/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "i2c.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "oled.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

typedef struct task_tcb {
  uint32_t *sp;             // 任务栈指针
  // uint32_t time_slice;      // 剩余时间片
  void (*task_func)(void);  // 任务函数指针
  struct task_tcb *next;    // 下一个任务指针
} task_tcb_t;

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#define TASK_STACK_SIZE 128 // 任务栈大小/字
#define TIME_SLICE      50  // 轮转时间片/ms
#define MAX_TASKS       8   // 最大任务数

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

task_tcb_t task_pool_tcb[MAX_TASKS];
uint32_t task_pool_stack[MAX_TASKS][TASK_STACK_SIZE];
// uint32_t task_pool_used = 0;

task_tcb_t *current_task = task_pool_tcb; 

uint16_t key_state = 0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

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

static inline void next_task()
{
  SysTick->VAL = SysTick->LOAD;
  SCB->ICSR = SCB_ICSR_PENDSVSET_Msk;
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

void system_task(void)
{
  while (1) {
    OLED_Refresh();
    OLED_Clear();
    OLED_DrawInt(2, 2, (SysTick->LOAD - SysTick->VAL) / (SystemCoreClock / 1000));
    Key_Read();
    next_task();
  }
}

static uint16_t x;
void task1(void)
{
  while (1) {
    x++;
    OLED_DrawInt(2, 12, x);
    if (key_state & 128)
    return;
    next_task();
  }
}

static uint16_t last_key_state = 0;
void task2(void)
{
  while (1) {
    OLED_DrawInt(2, 22, key_state);
    for (uint8_t i = 0; i < 4; i++)
    for (uint8_t j = 0; j < 4; j++)
    if (key_state & (1 << (i * 4 + j)))
    OLED_FillRect(2+i*4, 32+j*4, 4+i*4, 34+j*4);
    if (last_key_state & ~key_state & 8)
    new_task(task1);
    last_key_state = key_state;
    next_task();
  }
}

void task3(void)
{
  while (1) {
    LL_GPIO_TogglePin(ERROR_STATE_GPIO_Port, ERROR_STATE_Pin);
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


/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_AFIO);
  LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_PWR);

  /* System interrupt init*/
  NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);

  /* SysTick_IRQn interrupt configuration */
  NVIC_SetPriority(SysTick_IRQn, NVIC_EncodePriority(NVIC_GetPriorityGrouping(),15, 0));

  /** NOJTAG: JTAG-DP Disabled and SW-DP Enabled
  */
  LL_GPIO_AF_Remap_SWJ_NOJTAG();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */
  NVIC_SetPriority(SysTick_IRQn, 0xFF);
  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_I2C1_Init();
  /* USER CODE BEGIN 2 */

  // 设置 PendSV 中断优先级
  NVIC_SetPriority(PendSV_IRQn, 0xFF);

  task_stack_init(task_pool_tcb, system_task, task_pool_stack[0]);
  task_pool_tcb->next = task_pool_tcb;

  // new_task(task1);
  new_task(task2);
  new_task(task3);

  OLED_Init();

  start_scheduler();

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  LL_FLASH_SetLatency(LL_FLASH_LATENCY_2);
  while(LL_FLASH_GetLatency()!= LL_FLASH_LATENCY_2)
  {
  }
  LL_RCC_HSE_Enable();

   /* Wait till HSE is ready */
  while(LL_RCC_HSE_IsReady() != 1)
  {

  }
  LL_RCC_PLL_ConfigDomain_SYS(LL_RCC_PLLSOURCE_HSE_DIV_1, LL_RCC_PLL_MUL_9);
  LL_RCC_PLL_Enable();

   /* Wait till PLL is ready */
  while(LL_RCC_PLL_IsReady() != 1)
  {

  }
  LL_RCC_SetAHBPrescaler(LL_RCC_SYSCLK_DIV_1);
  LL_RCC_SetAPB1Prescaler(LL_RCC_APB1_DIV_2);
  LL_RCC_SetAPB2Prescaler(LL_RCC_APB2_DIV_1);
  LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_PLL);

   /* Wait till System clock is ready */
  while(LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_PLL)
  {

  }
  LL_Init1msTick(72000000);
  LL_SetSystemCoreClock(72000000);
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */