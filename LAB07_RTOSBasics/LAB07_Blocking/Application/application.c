/**
 * @file app_main.c
 * @brief Application entry point.
 * @author Philipp Schilk, 2024
 */

#include "application.h"

#include "main.h"

#include "FreeRTOS.h"
#include "task.h"

// ==== Static Variables =======================================================

#define STACK_SIZE 200

TaskHandle_t task_a = 0;              // Task handle.
StaticTask_t task_a_tcb = {0};        // Task tcb.
StackType_t task_a_stack[STACK_SIZE]; // Task stack.

TaskHandle_t task_b = 0;              // Task handle.
StaticTask_t task_b_tcb = {0};        // Task tcb.
StackType_t task_b_stack[STACK_SIZE]; // Task stack.

// ==== TASK A =================================================================

static void task_a_entry(void *args) {

  // Inform tonbandgeraet that the RTOS has started running:
  tband_freertos_scheduler_started();

  UNUSED(args);

  uint64_t count = 0;
  while (1) {
    count++;
    HAL_GPIO_TogglePin(LED1_GPIO_Port, LED1_Pin);

    // TODO: Sleep for 100 ms (using the RTOS sleep function!)
    vTaskDelay(pdMS_TO_TICKS(100));

    // TODO: Start/resume thread b in the 10th loop iteration.
    if (count == 10) {
      vTaskResume(task_b);
    }
  }
}

// ==== TASKS B ================================================================

static void task_b_entry(void *args) {

  UNUSED(args);

  // TODO: Turn ON LED2, Delay for 5000ms using the HAL_Delay() function, Turn OFF LED2.
  HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_SET);
  
  for (int i = 0; i < 500; i++) {
    taskYIELD(); // yield to allow other tasks to run
    HAL_Delay(10);
  }
  HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_RESET);

  // After this, task B finishes by deleting itself.
  // This is required because FreeRTOS does not allow task functions to return!
  vTaskDelete(task_b);
}

// ==== APPLICATION DEFINE =====================================================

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

  // Create task a:
  task_a = xTaskCreateStatic(task_a_entry, // Function that implements the task.
                             "task_a",     // Text name for the task.
                             STACK_SIZE,   // Number of indexes in the stack array.
                             0,            // Parameter passed into the task.
                             3,            // Priority at which the task is created.
                             task_a_stack, // Array to use as the task's stack.
                             &task_a_tcb); // Variable to hold the task's TCB.

  // Check for error:
  if (task_a == 0) return 1;

  // Create task b:
  task_b = xTaskCreateStatic(task_b_entry, // Function that implements the task.
                             "task_b",     // Text name for the task.
                             STACK_SIZE,   // Number of indexes in the stack array.
                             0,            // Parameter passed into the task.
                             2,            // Priority at which the task is created.
                             task_b_stack, // Array to use as the task's stack.
                             &task_b_tcb); // Variable to hold the task's TCB.

  // Check for error:
  if (task_b == 0) return 1;

  // Suspend task b so it does not start when the scheduler is started.
  vTaskSuspend(task_b);

  // Start the FreeRTOS scheduler to allow tasks to run:
  vTaskStartScheduler(); // never returns
  return 0;
}
