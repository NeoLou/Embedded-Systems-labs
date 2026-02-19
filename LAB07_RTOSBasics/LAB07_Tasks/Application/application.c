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

TaskHandle_t task1 = 0;              // Task handle.
StaticTask_t task1_tcb = {0};        // Task tcb.
StackType_t task1_stack[STACK_SIZE]; // Task stack.

// TODO create a task handle, buffer, and stack array for a second task.
TaskHandle_t task2 = 0;              
StaticTask_t task2_tcb = {0};        
StackType_t task2_stack[STACK_SIZE];

// ==== Task 1 =================================================================

void task1_entry(void *args) {
  UNUSED(args);

  // Inform tonbandgeraet that the RTOS has started running:
  tband_freertos_scheduler_started();

  uint64_t count = 0;
  while (1) {
    count++;
    HAL_GPIO_TogglePin(LED1_GPIO_Port, LED1_Pin);

    // TODO: Put the current task to sleep for 100ms:
    vTaskDelay(pdMS_TO_TICKS(100));

    // TODO: In the 10th loop iteration, resume task 2 allowing it to 
    //       run for the first time:
    if (count == 10) {
      vTaskResume(task2);
    }

    // TODO: In the 20th loop iteration, suspend task 2 again:
    if (count == 20) {
      vTaskSuspend(task2);
    }
  }
}

// ==== Task 2 =================================================================

// TODO: Implement the entry function for task 2.
//       Task 2 should do the following in an infinite loop:
//          - Sleep for 50ms
//          - Toggle LED2
void task2_entry(void *args) {
  
  UNUSED(args);

  while (1) {
    // Sleep for 50ms
    vTaskDelay(pdMS_TO_TICKS(50));

    // Toggle LED2
    HAL_GPIO_TogglePin(LED2_GPIO_Port, LED2_Pin);
  }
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

  // TODO: Create thread 2. Use the same settings as thread 1
  //       Make sure to use the correct handle, stack, and entry funciton.
  task2 = xTaskCreateStatic(
    task2_entry, "task2", STACK_SIZE, 
    0, 2, task2_stack, &task2_tcb
  );

  // TODO: Suspend task 2 so it does not start when the scheduler is started.
  vTaskSuspend(task2);

  // Start the FreeRTOS scheduler to allow tasks to run:
  vTaskStartScheduler(); // never returns
  return 0;
}
