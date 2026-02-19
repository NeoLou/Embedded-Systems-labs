/**
 * @file application.c
 * @brief Mutex Problems: Priority Inversion.
 * @author Philipp Schilk, 2024
 */

#include "application.h"

#include "main.h"

#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

// ==== Static Variables =======================================================

#define STACK_SIZE 200

TaskHandle_t taskA = 0;              // Task handle.
StaticTask_t taskA_tcb = {0};        // Task tcb.
StackType_t taskA_stack[STACK_SIZE]; // Task stack.

TaskHandle_t taskBlocker = 0;              // Task handle.
StaticTask_t taskBlocker_tcb = {0};        // Task tcb.
StackType_t taskBlocker_stack[STACK_SIZE]; // Task stack.

TaskHandle_t taskB = 0;              // Task handle.
StaticTask_t taskB_tcb = {0};        // Task tcb.
StackType_t taskB_stack[STACK_SIZE]; // Task stack.

SemaphoreHandle_t mutex = 0;       // Mutex handle.
StaticSemaphore_t mutex_buf = {0}; // Mutex buffer.

// ==== Task A =================================================================

void taskA_entry(void *args) {
  UNUSED(args);

  // Inform tonbandgeraet that the RTOS has started running:
  tband_freertos_scheduler_started();

  while (1) {
    // TODO Obtain the mutex/semaphore with an infinite timeout. Continue to the next loop iteration
    //      if this fails.
    if (xSemaphoreTake(mutex, portMAX_DELAY) != pdTRUE) {
      continue;
    }

    // TODO Toggle LED1:
    HAL_GPIO_TogglePin(LED1_GPIO_Port, LED1_Pin);

    // TODO Release the mutex/semaphore again:
    xSemaphoreGive(mutex);

    // Sleep for 200ms:
    vTaskDelay(pdMS_TO_TICKS(200));
  }
}

// ==== Task "The Blocker" =====================================================

void taskBlocker_entry(void *args) {
  // A task that never yields
  UNUSED(args);
  while (1) {
  }
}

// ==== Task B =================================================================

void taskB_entry(void *args) {
  UNUSED(args);
  uint32_t count = 0;
  while (1) {
    count++;

    // TODO Obtain the mutex/semaphore with an infinite timeout. Continue to the next loop iteration
    //      if this fails.
    if (xSemaphoreTake(mutex, portMAX_DELAY) != pdTRUE) {
      continue;
    }

    // TODO Toggle LED2:
    HAL_GPIO_TogglePin(LED2_GPIO_Port, LED2_Pin);

    // TODO On the 20th iteration, resume the "blocker" task:
    if (count == 20) {
      vTaskResume(taskBlocker);
    }

    // TODO Release the mutex/semaphore again:
    xSemaphoreGive(mutex);

    // Sleep for 100ms:
    vTaskDelay(pdMS_TO_TICKS(100));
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

  // ---- Create task A: ----
  taskA = xTaskCreateStatic(taskA_entry, // Function that implements the task.
                            "taskA",     // Text name for the task.
                            STACK_SIZE,  // Number of indexes in the stack array.
                            0,           // Parameter passed into the task.
                            3,           // Priority at which the task is created.
                            taskA_stack, // Array to use as the task's stack.
                            &taskA_tcb); // Variable to hold the task's TCB.

  // Check for error:
  if (taskA == 0) return 1;

  // ---- Create task 2: -----
  taskB = xTaskCreateStatic(taskB_entry, // Function that implements the task.
                            "taskB",     // Text name for the task.
                            STACK_SIZE,  // Number of indexes in the stack array.
                            0,           // Parameter passed into the task.
                            1,           // Priority at which the task is created.
                            taskB_stack, // Array to use as the task's stack.
                            &taskB_tcb); // Variable to hold the task's TCB.

  // Check for error:
  if (taskB == 0) return 1;

  // ---- Create "The Blocker": ----
  taskBlocker = xTaskCreateStatic(taskBlocker_entry, // Function that implements the task.
                                  "Blocker",         // Text name for the task.
                                  STACK_SIZE,        // Number of indexes in the stack array.
                                  0,                 // Parameter passed into the task.
                                  2,                 // Priority at which the task is created.
                                  taskBlocker_stack, // Array to use as the task's stack.
                                  &taskBlocker_tcb); // Variable to hold the task's TCB.

  // Check for error:
  if (taskBlocker == 0) return 1;

  // Suspend the blocker so it does not immediatly start running:
  vTaskSuspend(taskBlocker);

  // ---- Create mutex ----

  mutex = xSemaphoreCreateMutexStatic(&mutex_buf);

  if (mutex == 0) return 1;

  // Start the FreeRTOS scheduler to allow tasks to run:
  vTaskStartScheduler(); // never returns
  return 0;
}
