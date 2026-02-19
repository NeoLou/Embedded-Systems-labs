/**
 * @file   : main.c
 * @brief  : Exercise 1.2: Blinky
 * @author : Philipp Schilk, 2023
 *
 * Flash leds by configuring the relevant GPIO pins as outputs
 * and toggling them.
 */

/* Includes ------------------------------------------------------------------*/
#include "main.h"

void SystemClock_Config(void);

/**
 * @brief  The application entry point.
 * @retval int
 */
int main(void) {

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  // TODO: All sections that require work are marked with such 'TODO' comments.
  // '______' indicate placeholders that have to be completed.

  // TODO: Enable the GPIO ports to which the LEDs are connected by enabling
  // their clock.
  // Note: Replace 'x' with the correct port letters, the function is otherwise correct.
  // __HAL_RCC_GPIOx_CLK_ENABLE();
  // __HAL_RCC_GPIOx_CLK_ENABLE();

  // TODO: Create two GPIO_InitTypeDef structs which contain the configuration
  // settings we want to apply to the two GPIO pins:
  // GPIO_InitTypeDef led1_config = {
  //     ______
  // };
  // GPIO_InitTypeDef led2_config = {
  //     ______
  // };

  // TODO: Apply these settings to the relevant pins/ports:
  // ______;
  // ______;

  //$ START SOL
  // Enable the GPIO ports to which the LEDs are connected by their clock:
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();

  // Create two GPIO_InitTypeDef structs which contain the configuration
  // settings we want to apply to the two GPIO pins:
  GPIO_InitTypeDef led1_config = {
      .Pin = GPIO_PIN_6,             // Which pin we want to configure, defined in main.h
      .Mode = GPIO_MODE_OUTPUT_PP, // Pin should be a push-pull (i.e. normal) output
      .Pull = GPIO_NOPULL,         // No pull-up or pull-down resistors.
      .Speed = GPIO_SPEED_FAST,    // Fast GPIO speed.
  };
  GPIO_InitTypeDef led2_config = {
      .Pin = GPIO_PIN_7,             // Which pin we want to configure, defined in main.h
      .Mode = GPIO_MODE_OUTPUT_PP, // Pin should be a push-pull (i.e. normal) output
      .Pull = GPIO_NOPULL,         // No pull-up or pull-down resistors.
      .Speed = GPIO_SPEED_FAST,    // Fast GPIO speed.
  };

  // Apply these settings to the relevant pin/port:
  HAL_GPIO_Init(GPIOB, &led1_config); // Port defined in main.h
  HAL_GPIO_Init(GPIOC, &led2_config); // Port defined in main.h

  // A few clarifications:
  //  - "Push-Pull": This is a "normal" output pin, that can be driven high or low.
  //                 Alternatively a pin can be configured as "open drain"
  //                 (GPIO_MODE_OUTPUT_OD). An open-drain output can only drive
  //                 its pin to ground/low or leave it 'floating' in a high-impedance
  //                 state.
  //  - "Fast GPIO": Controls the drive strength of the output driver which influences
  //                 the rise and fall time of the output: How long it takes to complete
  //                 a high-to-low or low-to-high transition. This is very important
  //                 in commercial products to control EMC emissions. A faster rise
  //                 may add high frequency information to a signal, which can cause
  //                 emissions that are unacceptable in consumer device.

  //$ END

  /* Configure the system clock */
  SystemClock_Config();

  // Task 2: Toggle LEDs using the HAL functions.
  while (1) {
    //$ START SOL

    // Toggle the outputs:
    HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_6);
    HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_7);

    // Wait for 500ms:
    HAL_Delay(500);

    //$ END

    // TODO: Call the relevant HAL function to toggle the LED1 output pin:
    // ______;

    // TODO: Call the relevant HAL function to toggle the LED2 output pin:
    // ______;

    // TODO: Call the relevant HAL function to create a 500ms delay:
    // ______;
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
