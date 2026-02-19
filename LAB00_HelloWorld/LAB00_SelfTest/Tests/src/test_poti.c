/**
 * @file test_poti.c
 * @brief Verify potentiometer.
 * @author Philipp Schilk 2023
 */

#include "test_poti.h"
#include "barchart.h"
#include "main.h"
#include <inttypes.h>
#include <stdio.h>

bool validate_position(uint32_t min, uint32_t max, char *pos_name, char *label) {
  unsigned int count = 0;
  while (1) {
    uint32_t i = HAL_ADC_GetValue(&hadc1);
    printf("\r\n\r\n");
    printf("Turn poti to %s position...\r\n", pos_name);
    printf("Press ENTER to abort.\r\n");
    print_bar_char(i * 20 / 4095, 20);
    printf(" %" PRIu32 "/4095\r\n", i);
    printf(" %s\r\n", label);

    if (i < max && i >= min) {
      return true;
    }
    if (count > 50) {
      printf("Timeout!\r\n");
      return false;
    }

    if (!HAL_GPIO_ReadPin(BTN_ENTER_GPIO_Port, BTN_ENTER_Pin)) {
      printf("Abort!\r\n");
      return false;
    }
    count++;

    HAL_Delay(500);
  }
}

bool test_poti(void) {

  // Start ADC:
  if (HAL_ADC_Start(&hadc1) != HAL_OK) {
    printf("Failed to start ADC.\r\n");
    return false;
  }

  HAL_Delay(10);

  // Test minimum:
  if (!validate_position(0, 50, "minimum", "^")) {
    HAL_ADC_Stop(&hadc1);
    return false;
  }

  // Test middle:
  printf("Turn poti to middle position...\r\n");
  printf("Press ENTER to abort.\r\n");
  if (!validate_position(1800, 2200, "middle", "        ^^^")) {
    HAL_ADC_Stop(&hadc1);
    return false;
  }

  // Test maximum:
  printf("Turn poti to maximum position...\r\n");
  printf("Press ENTER to abort.\r\n");
  if (!validate_position(4000, 4096, "maximum", "                   ^")) {
    HAL_ADC_Stop(&hadc1);
    return false;
  }

  HAL_ADC_Stop(&hadc1);

  return true;
}
