/**
 * @file application.c
 * @brief Basic RTOS Logging Task.
 * @author Philipp Schilk, 2024
 */

#include "application.h"

#include <stdarg.h>

#include "main.h"
#include "rtos_logf.h"

#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

// ==== Static Variables =======================================================

#define STACK_SIZE 500

TaskHandle_t task1 = 0;              // Task handle.
StaticTask_t task1_tcb = {0};        // Task control block.
StackType_t task1_stack[STACK_SIZE]; // Task stack.

TaskHandle_t task2 = 0;              // Task handle.
StaticTask_t task2_tcb = {0};        // Task control block.
StackType_t task2_stack[STACK_SIZE]; // Task stack.

// ==== Task 1 =================================================================

void task1_entry(void *args) {
  UNUSED(args);

  // Inform tonbandgeraet that the RTOS has started running:
  tband_freertos_scheduler_started();

  LOGF_INF("Started!\r\n");          // Part 2.
  LOGF_ERR("This is an error!\r\n"); // Part 2.
  for (int i = 0; i < 5; i++) {
    HAL_GPIO_TogglePin(LED1_GPIO_Port, LED1_Pin);
    vTaskDelay(10);
    LOGF_DBG("Loop %i\r\n", i);      // Part 2
    
    // Part 1: Use rtos_logf to log messages from this task.
    // rtos_logf(0, "Task %d: %i\r\n", 1, i);
  }
  LOGF_INF("Done!\r\n");             // Part 2

  // FreeRTOS tasks may not return - they must self-delete!
  vTaskDelete(0);
}

// ==== Task 2 =================================================================

void task2_entry(void *args) {
  UNUSED(args);

  LOGF_INF("Started!\r\n");           // Part 2.
  LOGF_WRN("This is a warning!\r\n"); // Part 2.
  for (int i = 0; i < 5; i++) {
    HAL_GPIO_TogglePin(LED2_GPIO_Port, LED2_Pin);
    LOGF_DBG("Loop %i\r\n", i);       // Part 2.

    // Part 1: Use rtos_logf to log messages from this task.
    // rtos_logf(0, "Task %d: %i\r\n", 2, i);

    vTaskDelay(10);

  }
  LOGF_INF("Done!\r\n");              // Part 2.

  // FreeRTOS tasks may not return - they must self-delete!
  vTaskDelete(0);
}

// ==== Entry Point ============================================================

/**
 * @brief Application Entry Point.
 *
 * Initializes all RTOS resources & starts the scheduler. If this is done successfully,
 * it never returns and hands control to FreeRTOS. If initialization fails, it returns
 * an error code.
 */
int app_main(void) {

  // Start tracer acquisition:
  tband_gather_system_metadata();
  if (tband_trigger_snapshot() != 0) return 1;

  // ---- Create task 1: ----
  task1 = xTaskCreateStatic(task1_entry, // Function that implements the task.
                            "mytask1",   // Text name for the task.
                            STACK_SIZE,  // Number of indexes in the stack array.
                            0,           // Parameter passed into the task.
                            2,           // Priority at which the task is created.
                            task1_stack, // Array to use as the task's stack.
                            &task1_tcb); // Variable to hold the task's TCB.

  if (task1 == 0) return 1; // Check for error.

  // ---- Create task 2: ----
  task2 = xTaskCreateStatic(task2_entry, // Function that implements the task.
                            "mytask2",   // Text name for the task.
                            STACK_SIZE,  // Number of indexes in the stack array.
                            0,           // Parameter passed into the task.
                            2,           // Priority at which the task is created.
                            task2_stack, // Array to use as the task's stack.
                            &task2_tcb); // Variable to hold the task's TCB.

  if (task2 == 0) return 1; // Check for error.

  // ---- Setup Logging: ----
  // TODO Part 1: Call rtos_logf_init() to setup the logging system. Remember to
  //              check for errors!
  if (rtos_logf_init() != 0) return 1;

  // Start the FreeRTOS scheduler to allow tasks to run:
  vTaskStartScheduler(); // never returns
  return 0;
}
