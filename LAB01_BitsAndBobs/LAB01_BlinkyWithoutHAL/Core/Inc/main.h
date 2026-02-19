/**
 * @file   : main.h
 * @brief  : Exercise: Blinky without HAL
 * @author : Philipp Schilk, 2023
 */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Defines -------------------------------------------------------------------*/

#define LED1_GPIO_Port GPIOB
#define LED1_Pin       GPIO_PIN_6
#define LED2_GPIO_Port GPIOC
#define LED2_Pin       GPIO_PIN_7

/* Includes ------------------------------------------------------------------*/
#include "stm32l4xx_hal.h"

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
