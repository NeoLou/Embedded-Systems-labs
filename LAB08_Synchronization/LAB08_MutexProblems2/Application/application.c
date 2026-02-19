/**
 * @file application.c
 * @brief Application entry point.
 * @author Philipp Schilk, 2024
 */

#include "application.h"

#include "main.h"

#include "FreeRTOS.h"
#include "semphr.h"
#include "stm32l4xx_hal_gpio.h"
#include "task.h"

// ==== Static Variables =======================================================

#define STACK_SIZE 400

TaskHandle_t taskA = 0;              // Task handle.
StaticTask_t taskA_tcb = {0};        // Task tcb.
StackType_t taskA_stack[STACK_SIZE]; // Task stack.

TaskHandle_t taskB = 0;              // Task handle.
StaticTask_t taskB_tcb = {0};        // Task tcb.
StackType_t taskB_stack[STACK_SIZE]; // Task stack.

SemaphoreHandle_t mutex_a = 0;       // Mutex handle.
StaticSemaphore_t mutex_a_buf = {0}; // Mutex buffer.

SemaphoreHandle_t mutex_b = 0;       // Mutex handle.
StaticSemaphore_t mutex_b_buf = {0}; // Mutex buffer.

// ==== Task A =================================================================

void taskA_entry(void *args) {
  UNUSED(args);

  // Inform tonbandgeraet that the RTOS has started running:
  tband_freertos_scheduler_started();

  while (1) {
    // TODO Obtain mutex A with an infinite timeout. If this fails, continue
    //      to the next loop iteration.
    if (xSemaphoreTake(mutex_a, 5) != pdTRUE) {
      continue;
    }

    // Sleep for one tick:
    vTaskDelay(1);

    // TODO Obtain mutex B with an infinite timeout. If this fails, return
    //      mutex A and continue to the next loop iteration.
    if (xSemaphoreTake(mutex_b, 5) != pdTRUE) {
      xSemaphoreGive(mutex_a);
      continue;
    }

    // TODO Toggle LED1:
    HAL_GPIO_TogglePin(LED1_GPIO_Port, LED1_Pin);

    // TODO Release both mutexes:
    xSemaphoreGive(mutex_b);
    xSemaphoreGive(mutex_a);

    // Sleep for 100ms:
    vTaskDelay(pdMS_TO_TICKS(100));
  }
}

// ==== Task B =================================================================

void taskB_entry(void *args) {
  UNUSED(args);

  while (1) {
    // TODO Obtain mutex B with an infinite timeout. If this fails, continue
    //      to the next loop iteration.
    if (xSemaphoreTake(mutex_b, 2) != pdTRUE) {
      continue;
    }

    // Sleep for one tick:
    vTaskDelay(1);

    // TODO Obtain mutex A with an infinite timeout. If this fails, return
    //      mutex B and continue to the next loop iteration.
    if (xSemaphoreTake(mutex_a, 2) != pdTRUE) {
      xSemaphoreGive(mutex_b);
      continue;
    }

    // TODO Toggle LED2:
    HAL_GPIO_TogglePin(LED2_GPIO_Port, LED2_Pin);

    // TODO Release both mutexes:
    xSemaphoreGive(mutex_a);
    xSemaphoreGive(mutex_b);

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

  // ---- Create task B: -----
  taskB = xTaskCreateStatic(taskB_entry, // Function that implements the task.
                            "taskB",     // Text name for the task.
                            STACK_SIZE,  // Number of indexes in the stack array.
                            0,           // Parameter passed into the task.
                            1,           // Priority at which the task is created.
                            taskB_stack, // Array to use as the task's stack.
                            &taskB_tcb); // Variable to hold the task's TCB.

  // Check for error:
  if (taskB == 0) return 1;

  // ---- Create mutex a + b ----

  mutex_a = xSemaphoreCreateMutexStatic(&mutex_a_buf);
  if (mutex_a == 0) return 1;

  mutex_b = xSemaphoreCreateMutexStatic(&mutex_b_buf);
  if (mutex_b == 0) return 1;

  // Start the FreeRTOS scheduler to allow tasks to run:
  vTaskStartScheduler(); // never returns
  return 0;
}
