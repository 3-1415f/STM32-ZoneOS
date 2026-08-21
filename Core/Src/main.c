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
#include "mem.h"
#include "sys.h"
#include "window.h"
#include <string.h>

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

const char face[] = {
0x0, 0x24, 0x0, 0x0, 0x3c, 0x42, 0x81, 0x0
};

/**
 * @brief  Black Screen Of Death
 * @retval None
 */
void BSOD(void)
{
  LL_SYSTICK_DisableIT();

  LL_GPIO_ResetOutputPin(ERROR_STATE_GPIO_Port, ERROR_STATE_Pin);

  if (LL_I2C_IsActiveFlag_BUSY(I2C1)) {
    LL_I2C_Disable(I2C1);
    uint32_t t = 100000;
    while (LL_I2C_IsActiveFlag_BUSY(I2C1) && t--);
    LL_I2C_Enable(I2C1);
  }

  if (!LL_I2C_IsActiveFlag_BUSY(I2C1)) {
    OLED_Clear();
    OLED_DrawString(2, 2, 16, "HardFault");
    for (uint8_t i = 0; i < sizeof(face); i++)
      oled_buf[2][i] = face[i];
    OLED_Refresh();
  }

  for (volatile uint32_t i = 0; i < 1000000; i++);
  NVIC_SystemReset();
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

window_t *win;
uint8_t a = 0;
uint16_t last_key_state = 0;
void task2(void)
{
  win = window_create(45, 33, "Win1");
  for (uint32_t i = 0; i < win->w; i++)
    for (uint32_t j = 0; j < (win->h+7)/8; j++)
      win->buf[j*(win->w+31&~31)+i] = 0b10101010;
  while (1) {
    for (uint8_t i = 0; i < 4; i++)
    for (uint8_t j = 0; j < 4; j++)
    if (key_state & (1 << (i * 4 + j)))
    OLED_FillRect(2+i*4, 32+j*4, 4+i*4, 34+j*4);
    if (key_state & ~last_key_state & 64)
      a = !a;
    if (a)
    {
      // if (key_state & 0b111000000000)
      // win->x++;
      // if (key_state & 0b1110)
      // win->x--;
      // if (key_state & 0b100010001000)
      // win->y++;
      // if (key_state & 0b1000100010)
      // win->y--;
    }
    else
    {
      if (key_state & 0b111000000000)
      window_resize(win, win->w+1, win->h);
      if (key_state & 0b1110 && win->w > 0)
      window_resize(win, win->w-1, win->h);
      if (key_state & 0b100010001000)
      window_resize(win, win->w, win->h+1);
      if (key_state & 0b1000100010 && win->h > 0)
      window_resize(win, win->w, win->h-1);
      for (uint32_t i = 0; i < win->w; i++)
        for (uint32_t j = 0; j < (win->h+7)/8; j++)
          win->buf[j*(win->w+31&~31)+i] = 0b10101010;
    }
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