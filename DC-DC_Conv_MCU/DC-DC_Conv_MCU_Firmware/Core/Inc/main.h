/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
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

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32g4xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
# define LED_1_ON   HAL_GPIO_WritePin(GPIOE, GPIO_PIN_3, GPIO_PIN_SET)
# define LED_1_OFF  HAL_GPIO_WritePin(GPIOE, GPIO_PIN_3, GPIO_PIN_RESET)

# define LED_2_ON   HAL_GPIO_WritePin(GPIOE, GPIO_PIN_4, GPIO_PIN_SET)
# define LED_2_OFF  HAL_GPIO_WritePin(GPIOE, GPIO_PIN_4, GPIO_PIN_RESET)

# define LED_3_ON   HAL_GPIO_WritePin(GPIOE, GPIO_PIN_5, GPIO_PIN_SET)
# define LED_3_OFF  HAL_GPIO_WritePin(GPIOE, GPIO_PIN_5, GPIO_PIN_RESET)

# define LED_4_ON   HAL_GPIO_WritePin(GPIOE, GPIO_PIN_6, GPIO_PIN_SET)
# define LED_4_OFF  HAL_GPIO_WritePin(GPIOE, GPIO_PIN_6, GPIO_PIN_RESET)

# define LED_5_ON   HAL_GPIO_WritePin(GPIOF, GPIO_PIN_9, GPIO_PIN_SET)
# define LED_5_OFF  HAL_GPIO_WritePin(GPIOF, GPIO_PIN_9, GPIO_PIN_RESET)

# define LED_6_ON   HAL_GPIO_WritePin(GPIOF, GPIO_PIN_10, GPIO_PIN_SET)
# define LED_6_OFF  HAL_GPIO_WritePin(GPIOF, GPIO_PIN_10, GPIO_PIN_RESET)

# define START_ON   HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8, GPIO_PIN_SET)
# define START_OFF  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8, GPIO_PIN_RESET)

# define DELAY_ON   HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9, GPIO_PIN_SET)
# define DELAY_OFF  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9, GPIO_PIN_RESET)


# define TX_2   HAL_GPIO_WritePin(GPIOD, GPIO_PIN_10, GPIO_PIN_SET)
# define RX_2   HAL_GPIO_WritePin(GPIOD, GPIO_PIN_10, GPIO_PIN_RESET)
/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

void HAL_HRTIM_MspPostInit(HRTIM_HandleTypeDef *hhrtim);

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */
extern UART_HandleTypeDef huart3;

/* ADC monitor results, updated every 10 ms (volts). */
extern volatile float g_adc_vin_v;
extern volatile float g_adc_vout_v;
extern volatile float g_adc_u_half_v;
extern volatile float g_adc_vout_minus_mid_v;

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define ERR_OUT_Pin GPIO_PIN_2
#define ERR_OUT_GPIO_Port GPIOE
#define LED_1_Pin GPIO_PIN_3
#define LED_1_GPIO_Port GPIOE
#define LED_2_Pin GPIO_PIN_4
#define LED_2_GPIO_Port GPIOE
#define LED_3_Pin GPIO_PIN_5
#define LED_3_GPIO_Port GPIOE
#define LED_4_Pin GPIO_PIN_6
#define LED_4_GPIO_Port GPIOE
#define LED_5_Pin GPIO_PIN_9
#define LED_5_GPIO_Port GPIOF
#define LED_6_Pin GPIO_PIN_10
#define LED_6_GPIO_Port GPIOF
#define LED_1F2_Pin GPIO_PIN_2
#define LED_1F2_GPIO_Port GPIOF
#define EXT_INT_Pin GPIO_PIN_7
#define EXT_INT_GPIO_Port GPIOE
#define DIRECT_Pin GPIO_PIN_10
#define DIRECT_GPIO_Port GPIOD
#define START_Pin GPIO_PIN_8
#define START_GPIO_Port GPIOC
#define DELAY_Pin GPIO_PIN_9
#define DELAY_GPIO_Port GPIOC
#define BUTTON_Pin GPIO_PIN_8
#define BUTTON_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
