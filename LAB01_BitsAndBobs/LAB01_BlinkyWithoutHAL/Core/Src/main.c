/**
 * @file   : main.c
 * @brief  : Exercise: Blinky without HAL
 * @author : Philipp Schilk, 2023
 *
 * Flash leds without the HAL library, by directly manipulating the relevant
 * registers.
 */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include <stdint.h>

void SystemClock_Config(void);

/**
 * @brief  The application entry point.
 * @retval int
 */
int main(void) {

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  // Enable the GPIO ports to which the LEDs are connected by their clock:
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();

  // Create two GPIO_InitTypeDef structs which contain the configuration
  // settings we want to apply to the two GPIO pins:
  GPIO_InitTypeDef led1_config = {
      .Pin = LED1_Pin,             // Which pin we want to configure, defined in main.h
      .Mode = GPIO_MODE_OUTPUT_PP, // Pin should be a push-pull (i.e. normal) output
      .Pull = GPIO_NOPULL,         // No pull-up or pull-down resistors.
      .Speed = GPIO_SPEED_FAST,    // Fast GPIO speed.
  };
  GPIO_InitTypeDef led2_config = {
      .Pin = LED2_Pin,             // Which pin we want to configure, defined in main.h
      .Mode = GPIO_MODE_OUTPUT_PP, // Pin should be a push-pull (i.e. normal) output
      .Pull = GPIO_NOPULL,         // No pull-up or pull-down resistors.
      .Speed = GPIO_SPEED_FAST,    // Fast GPIO speed.
  };

  // Apply these settings to the relevant pin/port:
  HAL_GPIO_Init(LED1_GPIO_Port, &led1_config); // Port defined in main.h
  HAL_GPIO_Init(LED2_GPIO_Port, &led2_config); // Port defined in main.h

  /* Configure the system clock */
  SystemClock_Config();

  while (1) {
    // TODO: Create pointers that point at GPIOB's and GPIOC's ODR register:
    volatile uint32_t* GPIOB_ODR = (uint32_t*) 0x48000414;
    volatile uint32_t* GPIOC_ODR = (uint32_t*) 0x48000814;

    // TODO: Turn LED1 ON, by modifying the relevant ODR register:
    *GPIOB_ODR |= 0x40; // Use OR to set bit 6

    // Delay:
    HAL_Delay(500);

    // TODO: Turn LED1 OFF again:
    *GPIOB_ODR &= ~0x40; // Use AND to clear bit 6

    // TODO: Toggle LED2 using a single bitwise operation:
    *GPIOC_ODR ^= 0x80; // use XOR to toggle bit 7

    // Delay:
    HAL_Delay(500);
  }
}

/**
 * @brief System Clock Configuration
 * @retval None
 */
void SystemClock_Config(void) {
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
   */
  if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK) {
    Error_Handler();
  }

  /** Initializes the RCC Oscillators according to the specified parameters
   * in the RCC_OscInitTypeDef structure.
   */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_MSI;
  RCC_OscInitStruct.MSIState = RCC_MSI_ON;
  RCC_OscInitStruct.MSICalibrationValue = 0;
  RCC_OscInitStruct.MSIClockRange = RCC_MSIRANGE_6;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
   */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_MSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK) {
    Error_Handler();
  }
}

/**
 * @brief  This function is executed in case of error occurrence.
 * @retval None
 */
void Error_Handler(void) {
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1) {
  }
}

#ifdef USE_FULL_ASSERT
/**
 * @brief  Reports the name of the source file and the source line number
 *         where the assert_param error has occurred.
 * @param  file: pointer to the source file name
 * @param  line: assert_param error line source number
 * @retval None
 */
void assert_failed(uint8_t *file, uint32_t line) {
  while (1) {
    ;
  }
}
#endif /* USE_FULL_ASSERT */
