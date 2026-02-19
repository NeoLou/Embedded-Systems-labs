/**
 * @file application.c
 * @brief Basic RTOS Logging Task.
 * @author Philipp Schilk, 2024
 */

#include "application.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "main.h"

#include "FreeRTOS.h"
#include "portmacro.h"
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

// TODO Part 1: Create a semaphore handle and buffer for the semaphore that will
//              be used to indicate that a uart transmission has been completed.
StaticSemaphore_t uart_tx_done_semaphore_buffer;
SemaphoreHandle_t uart_tx_done_semaphore_handle;

// TODO Part 2: Create a mutex handle and buffer for the mutex used to protect
//              and serialize access to the logging system:
StaticSemaphore_t log_mutex_buffer;
SemaphoreHandle_t log_mutex_handle;

// ==== RTOS Logging ===========================================================

/**
 * @brief Basic UART logging function.
 *
 * @param msg  Message to log.
 * @param timeout  How long to wait for log to acquire the mutex and for the transmission
 *                 to complete (0, portMAX_DELAY, or some period in ticks).
 * @return 0 if successful, or -1 otherwise.
 */
int rtos_log(char *msg, TickType_t timeout) {

  int err = pdTRUE;

  // TODO Part 2: Acquire/lock the mutex with the timeout passed as an argument.
  //              IMPORTANT: Check the return code! If it is not pdTRUE, you must
  //              abort by returning -1. In this case you did not acquire
  //              the mutex and are not allowed to access the protected resource.
  if (xSemaphoreTake(log_mutex_handle, timeout) != pdTRUE) {
    return -1;
  }

  // TODO Part 1: Start a UART transmission sending the content of msg with
  //              interrupt when completed using HAL_UART_Transmit_IT(). If this
  //              fails, return -1.
  // HINT: You can use strlen(msg) to determine the length of the message.
  if (HAL_UART_Transmit_IT(&huart2, (uint8_t *)msg, strlen(msg)) != HAL_OK) {
    // TODO Part 2: IMPORTANT: if the UART transmission fails, you must also
    //              return/release the mutex. Otherwise the mutex will be lost and
    //              no thread will ever be able to log again!
    xSemaphoreGive(log_mutex_handle);
    return -1;
  }

  // TODO Part 1: Wait for the UART transmission to complete by waiting to acquire the
  //              UART-done semaphore with the timeout passed as an argument.
  //              If this fails, cancel the transmission by calling HAL_UART_AbortTransmit_IT(),
  //              then abort by returning -1.
  if (xSemaphoreTake(uart_tx_done_semaphore_handle, timeout) != pdTRUE) {
    HAL_UART_AbortTransmit_IT(&huart2);
    // TODO Part 2: IMPORTANT: If this fails, you must also return/release the mutex!
    //              Otherwise the mutex will be lost and no thread will ever be able to
    //              log again!
    xSemaphoreGive(log_mutex_handle);
    return -1;
  }


  // TODO Part 2: Return/release the mutex.
  xSemaphoreGive(log_mutex_handle);

  return 0;
}

// ==== RTOS LOGF ==============================================================

/**
 * @brief Basic UART logging function with formatting.
 *
 * @param fmt  printf-style format sting
 * @param timeout  How long to wait for log to acquire the mutex to complete
 *                 (0, portMAX_DELAY, or some period in ticks). Note that
 *                 a different timeout is used while waiting for the
 *                 UART transmission to complete.
 * @return 0 if successful, or -1 otherwise.
 */
int rtos_logf(char *fmt, TickType_t timeout, ...) {

  int err = pdTRUE;

  // TODO Part 4: Acquire/lock the mutex with the timeout as specified by the argument.
  //              IMPORTANT: Check the return code! If it is not pdTRUE, you must
  //              abort by returning -1. In this case you did not acquire the mutex 
  //              and are not allowed to access the protected resource.
  if (xSemaphoreTake(log_mutex_handle, timeout) != pdTRUE) {
    return -1;
  }

  // TODO Part 4: Call vprintf with the format string and variadic argument
  //              list this function was called with (see handout):
  va_list args;
  va_start(args, timeout);
  vprintf(fmt, args);
  va_end(args);

  // Flush stdout.
  // This ensures that everything is sent before we release the mutex - even if there
  // was no newline.
  fflush(stdout);

  // TODO Part 4: Unlock/return the mutex:
  xSemaphoreGive(log_mutex_handle);

  return 0;
}

int _write(int file, char *ptr, int len) {
  (void)file;

  // TODO Part 3: Start a UART transmission to send the contents of ptr with interrupt when
  //              completed using HAL_UART_Transmit_IT(). If this fails, return 0.
  if (HAL_UART_Transmit_IT(&huart2, (uint8_t *)ptr, len) != HAL_OK) {
    return 0;
  }

  // TODO Part 3: Wait for the UART transmission to complete by waiting to decrement the
  //              appropriate semaphore. Use a timeout of 10*len. If this fails, abort the
  //              transmission using HAL_UART_AbortTransmit_IT() and return 0.
  if (xSemaphoreTake(uart_tx_done_semaphore_handle, 10 * len) != pdTRUE) {
    HAL_UART_AbortTransmit_IT(&huart2);
    return 0;
  }

  return len;
}

// ==== UART Callback  =========================================================

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart) {
  if (huart == &huart2) {
    // TODO Part 1: Increment the "UART transmission complete" semaphore.
    BaseType_t pxHighPriorityTaskWoken = pdFALSE;
    xSemaphoreGiveFromISR(uart_tx_done_semaphore_handle, &pxHighPriorityTaskWoken);
    portYIELD_FROM_ISR(pxHighPriorityTaskWoken);
  }
}

// ==== Task 1 =================================================================

void task1_entry(void *args) {
  UNUSED(args);

  // Inform tonbandgeraet that the RTOS has started running:
  tband_freertos_scheduler_started();

  for (int i = 0; i < 10; i++) {
    HAL_GPIO_TogglePin(LED1_GPIO_Port, LED1_Pin);
    // rtos_log("Task 1\r\n", portMAX_DELAY);
    if (xSemaphoreTake(log_mutex_handle, portMAX_DELAY) != pdTRUE) {
      continue;
    }
    printf("Task1: %i\r\n", i);
    xSemaphoreGive(log_mutex_handle);

    // Let other task run if available to encourage conflicts:
    taskYIELD();
  }

  // FreeRTOS tasks may not return - they must self-delete!
  vTaskDelete(0);
}

// ==== Task 2 =================================================================

void task2_entry(void *args) {
  UNUSED(args);

  for (int i = 0; i < 10; i++) {
    HAL_GPIO_TogglePin(LED2_GPIO_Port, LED2_Pin);
    // rtos_log("Task 2\r\n", portMAX_DELAY);
    rtos_logf("Task2: %i\r\n", portMAX_DELAY, i);

    // Let other task run if available to encourage conflicts:
    taskYIELD();
  }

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

  // ---- Create uart-tx done semaphore: ----
  // TODO Part 1: Initialize your "UART transmission complete" semaphore.
  //              Give it a maximum count of 1 and an initial count of 0.
  //
  //              Make sure to handle errors by checking the return value!
  //
  //              If you want to give your semaphore a name in the Tonbandgerät
  //              trace viewer, you can do so as follows:
  //              tband_freertos_counting_semaphore_name(my_semph_handle, "my_semph");
  uart_tx_done_semaphore_handle = xSemaphoreCreateCountingStatic(1, 0, &uart_tx_done_semaphore_buffer);
  if (uart_tx_done_semaphore_handle == NULL) return 1;
    tband_freertos_counting_semaphore_name(uart_tx_done_semaphore_handle, "uart_tx_done_semaphore");

  // ---- Create log mutex: ----
  // TODO Part 2: Initialize your logging mutex.
  //
  //              Make sure to handle errors by checking the return value!
  //
  //              If you want to give your mutex a name in the Tonbandgerät
  //              trace viewer, you can do so as follows:
  //              tband_freertos_mutex_name(my_mutex_handle, "my_mutex");
  log_mutex_handle = xSemaphoreCreateMutexStatic(&log_mutex_buffer);
  if (log_mutex_handle == NULL) return 1;
  tband_freertos_mutex_name(log_mutex_handle, "log_mutex");

  // Start the FreeRTOS scheduler to allow tasks to run:
  vTaskStartScheduler(); // never returns
  return 0;
}
