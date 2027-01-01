/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    gpio.h
  * @brief   This file contains all the function prototypes for
  *          the gpio.c file
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2024 STMicroelectronics.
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
#ifndef __GPIO_H__
#define __GPIO_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* USER CODE BEGIN Private defines */
/* Same pins as the ID selector of the firmware */
#define ID_SELECTOR_0_Pin GPIO_PIN_5
#define ID_SELECTOR_1_Pin GPIO_PIN_6
#define ID_SELECTOR_2_Pin GPIO_PIN_7
#define ID_SELECTOR_GPIO_Port GPIOA

#define CELLBOARD_COUNT (6U)

/* USER CODE END Private defines */

void MX_GPIO_Init(void);

/* USER CODE BEGIN Prototypes */
/*!
 * \brief Configure the ID selector pins and read the ID of this cellboard
 *
 * \attention Must be called after MX_GPIO_Init and before BootInit
 */
void gpio_cellboard_id_init(void);

/*!
 * \brief Get the ID of this cellboard
 *
 * \return The ID, from 0 to 5 as in the firmware
 */
uint32_t gpio_get_cellboard_id(void);

/* USER CODE END Prototypes */

#ifdef __cplusplus
}
#endif
#endif /*__ GPIO_H__ */

