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

#include "main.h"

ADC_HandleTypeDef hadc1;  // Змінна для налаштування АЦП 1

/* USER CODE BEGIN PV */
uint32_t adcRawValue = 0;       // Поточне сире значення АЦП
uint32_t adcSum = 0;            // Сума значень АЦП за 60 вимірювань
float adcAverage = 0;           // Середнє значення АЦП
float calculatedVoltage = 0;    // Обчислена напруга у вольтах
const int samplingCount = 60;   // Кількість вимірювань для усереднення
/* USER CODE END PV */

void SystemClock_Config(void);       // Прототип функції конфігурації системного такту
static void MX_GPIO_Init(void);      // Прототип функції ініціалізації GPIO
static void MX_ADC1_Init(void);      // Прототип функції ініціалізації АЦП1

int main(void)
{
  HAL_Init();             // Ініціалізація HAL бібліотеки для роботи з апаратними засобами
  SystemClock_Config();   // Налаштування системного тактового генератора
  MX_GPIO_Init();         // Ініціалізація GPIO (вхідні/вихідні порти)
  MX_ADC1_Init();         // Ініціалізація АЦП1

  while (1)
  {
    adcSum = 0;  // Скидаємо суму перед новим циклом вимірювань

    // Виконуємо 60 вимірювань АЦП у режимі polling
    for (int i = 0; i < samplingCount; i++)
    {
      HAL_ADC_Start(&hadc1);  // Запуск одного перетворення АЦП

      // Очікуємо завершення перетворення з таймаутом 10 мс
      if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK)
      {
        adcRawValue = HAL_ADC_GetValue(&hadc1);  // Зчитуємо результат перетворення
        adcSum += adcRawValue;                    // Додаємо до суми
      }
    }

    // Обчислюємо середнє значення з 60 вимірювань
    adcAverage = (float)adcSum / samplingCount;

    // Формула перетворення для 12-бітного АЦП (0..4095) при Vref = 3.3V
    calculatedVoltage = (adcAverage * 3.3f) / 4095.0f;

    // Індикація порогу за допомогою світлодіодів
    if (adcAverage < 2050)
    {
      HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, GPIO_PIN_SET);    // Червоний УВІМК (напруга < 1.65V)
      HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12, GPIO_PIN_RESET);  // Зелений ВИМК
    }
    else
    {
      HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, GPIO_PIN_RESET);  // Червоний ВИМК (напруга > 1.65V)
      HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12, GPIO_PIN_SET);    // Зелений УВІМК
    }

    HAL_Delay(500);  // Затримка 500 мс між циклами вимірювань
  }
}

void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  __HAL_RCC_PWR_CLK_ENABLE();  // Увімкнення годинника живлення
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);  // Налаштування напруги регулятора

  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;  // Вибір внутрішнього генератора HSI
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;                    // Увімкнення HSI генератора
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;  // Калібрування за замовчуванням
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;              // Вимкнення PLL
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();  // Якщо сталася помилка, викликаємо обробник помилок
  }

  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;  // Вибір типів тактових сигналів
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;   // Вибір HSI як джерела системного такту
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;       // Подільник такту AHB = 1 (16 МГц)
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;        // Подільник такту APB1 = 1 (16 МГц)
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;        // Подільник такту APB2 = 1 (16 МГц)
  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();  // Якщо сталася помилка, викликаємо обробник помилок
  }
}

static void MX_ADC1_Init(void)
{
  ADC_ChannelConfTypeDef sConfig = {0};

  hadc1.Instance = ADC1;                                          // Вибір АЦП1
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV8;          // Тактування АЦП = PCLK / 8
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;                     // 12-бітна роздільна здатність (0..4095)
  hadc1.Init.ScanConvMode = DISABLE;                              // Вимкнення режиму сканування
  hadc1.Init.ContinuousConvMode = DISABLE;                        // Вимкнення безперервного режиму
  hadc1.Init.DiscontinuousConvMode = DISABLE;                     // Вимкнення переривчастого режиму
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE; // Без зовнішнього тригера
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;               // Запуск перетворення програмно
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;                     // Вирівнювання результату вправо
  hadc1.Init.NbrOfConversion = 1;                                 // Одне перетворення за запуск
  hadc1.Init.DMAContinuousRequests = DISABLE;                     // Вимкнення DMA запитів
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;                  // Прапор EOC після одного перетворення
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();  // Якщо сталася помилка, викликаємо обробник помилок
  }

  sConfig.Channel = ADC_CHANNEL_3;                    // Вибір каналу 3 (PA3 — потенціометр)
  sConfig.Rank = 1;                                   // Перший у черзі перетворень
  sConfig.SamplingTime = ADC_SAMPLETIME_480CYCLES;    // Час вибірки 480 циклів для точності
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();  // Якщо сталася помилка, викликаємо обробник помилок
  }
}

static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOA_CLK_ENABLE();  // Увімкнення годинника для порту A (PA3 — вхід АЦП)
  __HAL_RCC_GPIOD_CLK_ENABLE();  // Увімкнення годинника для порту D

  // Встановлення початкового стану світлодіодів — вимкнені
  HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12|GPIO_PIN_14, GPIO_PIN_RESET);

  // Налаштування PD12 (GREEN) та PD14 (RED) як виходів
  GPIO_InitStruct.Pin = GPIO_PIN_12|GPIO_PIN_14;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;   // Режим push-pull виходу
  GPIO_InitStruct.Pull = GPIO_NOPULL;           // Вимкнення підтягу
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;  // Низька швидкість перемикання
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);       // Ініціалізація GPIO порту D
}

void Error_Handler(void)
{
  __disable_irq();  // Вимкнення переривань
  while (1)
  {
  }
}

#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line)
{
}
#endif