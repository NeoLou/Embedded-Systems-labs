/**
 * @file app_main.c
 * @brief RTOS stack overflow exercise.
 * @author Philipp Schilk, 2024
 */

#include "application.h"

#include <inttypes.h>
#include <stdio.h>

#include "main.h"

#include "FreeRTOS.h"
#include "task.h"

// ==== Static Variables =======================================================

#define STACK_SIZE 256 + 232 // 232 StackStype_t = 928 bytes (to prevent stack overflow up to sum(100))

TaskHandle_t task1 = 0;              // Task handle.
StaticTask_t task1_tcb = {0};        // Task tcb.
StackType_t task1_stack[STACK_SIZE]; // Task stack.

// ==== Task 1 =================================================================

uint32_t sum_to(uint32_t n) {

  // The stack-overflow detector checks stack usage only on context switches.
  // To force a context switch, and therefor stack-usage check, we add a
  // 1-tick delay:
  vTaskDelay(1);

  // TODO: Implement summing of all positive integers up to n *recursively*:
  //           sum_to(0) = 0
  //           sum_to(n) = sum_to(n-1) + n, n >= 1
  if (n == 0) {
    return 0;
  }
  return sum_to(n - 1) + n;
}

void task1_entry(void *args) {
  UNUSED(args);

  // Inform tonbandgeraet that the RTOS has started running:
  tband_freertos_scheduler_started();

  for (uint32_t n = 1; n <= 1000; n++) {
    printf("sum_to(%02" PRIu32 ") = %" PRIu32 "\r\n", n, sum_to(n));

    // TODO: print the stack usage high-watermark (min amount of available
    // stack space left).
    UBaseType_t watermark = uxTaskGetStackHighWaterMark(task1);
    printf("  Stack high-watermark: %"PRIu32" bytes\r\n", watermark * sizeof(StackType_t));
  }

  // Suspend task:
  vTaskSuspend(task1);
  while (1) {
  }
}

// ==== Stack Overflow Handling ================================================

// TODO Implement a stack-error handler that prints an error message and then
//      calls Error_Handler()
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName) {
  // Print error message:
  printf("Stack overflow detected in task: %s\r\n", pcTaskName);

  // Call error handler:
  Error_Handler();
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

  // Create task 1:
  task1 = xTaskCreateStatic(task1_entry, // Function that implements the task.
                            "task1",     // Text name for the task.
                            STACK_SIZE,  // Number of indexes in the stack array.
                            0,           // Parameter passed into the task.
                            2,           // Priority at which the task is created.
                            task1_stack, // Array to use as the task's stack.
                            &task1_tcb); // Variable to hold the task's TCB.

  // Check for error:
  if (task1 == 0) return 1;

  // Start the FreeRTOS scheduler to allow tasks to run:
  vTaskStartScheduler(); // never returns
  return 0;
}
