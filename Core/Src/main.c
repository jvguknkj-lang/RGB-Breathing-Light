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
#include "tim.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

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

static volatile uint8_t keyChanged = 0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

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
  HAL_Init();

  /* USER CODE BEGIN Init */
  
  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_TIM3_Init();
  MX_TIM1_Init();
  /* USER CODE BEGIN 2 */

uint8_t color = 0;       // 当前颜色
uint8_t debouncing = 0;  // 消抖标志

uint32_t keyTime = 0;    // 按键计时
uint32_t stepTime = 0;   // 亮度更新计时
uint32_t phase = 0;      // 呼吸灯变化阶段

GPIO_PinState lastKey =
    HAL_GPIO_ReadPin(KEY2_GPIO_Port, KEY2_Pin);

// 启动三路PWM
if (HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1) != HAL_OK ||
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2) != HAL_OK ||
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_3) != HAL_OK)
{
    Error_Handler();
}

if (HAL_TIM_Encoder_Start(&htim1, TIM_CHANNEL_ALL) != HAL_OK)
{
    Error_Handler();
}

uint16_t lastCount = (uint16_t)__HAL_TIM_GET_COUNTER(&htim1);
int32_t pending = 0;
int32_t maxDuty = 50;  // 初始最大占空比 50%

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
while (1)
{
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

    uint32_t now = HAL_GetTick();

    // ========== 任务1：接收按键中断 ==========
    if (keyChanged)
    {
        keyChanged = 0;
        keyTime = now;
        debouncing = 1;
    }

    // ========== 任务2：按键消抖与颜色切换 ==========
    if (debouncing && now - keyTime >= 20U)
    {
        GPIO_PinState key =
            HAL_GPIO_ReadPin(KEY2_GPIO_Port, KEY2_Pin);

        if (!keyChanged)
        {
            debouncing = 0;

            if (lastKey == GPIO_PIN_SET &&
                key == GPIO_PIN_RESET)
            {
                color = (color + 1U) % 4U;

                // 切换颜色后重新开始呼吸
                phase = 0;
            }

            lastKey = key;
        }
    }

    // ========== 任务3：呼吸灯控制 ==========
    if (now - stepTime >= 10U)
    {
        stepTime = now;

        uint16_t count = (uint16_t)__HAL_TIM_GET_COUNTER(&htim1);
        int16_t delta = (int16_t)(count - lastCount);
        lastCount = count;

        pending += delta;
        int32_t steps = pending / 4;
        pending %= 4;

        maxDuty += steps * 5;
        if (maxDuty > 100) maxDuty = 100;
        if (maxDuty < 10)  maxDuty = 10;

        uint32_t wave = (phase <= 100U) ? phase : 200U - phase;
        uint32_t duty = wave * (uint32_t)maxDuty / 100U;

        // 红灯
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3,
            color == 1 ? duty : 0);

        // 绿灯
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2,
            color == 2 ? duty : 0);

        // 蓝灯
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1,
            color == 3 ? duty : 0);

        // 更新呼吸阶段
        phase = (phase + 1U) % 200U;
    }
}
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == KEY2_Pin)
    {
        keyChanged = 1;
    }
}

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
