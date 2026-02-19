/**
 * @file rtos_logf.c
 * @brief RTOS Logging Infrastructure.
 * @author Philipp Schilk, 2024
 */
#include "rtos_logf.h"

#include <inttypes.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "main.h"

#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

// ==== Settings/Definitions ===================================================

// Log level filter.
// Only messages with log level equal or higher than this value will
// be logged.
#define LOG_LEVEL LOG_LEVEL_DBG

// Amount of time a task should wait to acquire a log mutex:
// Part 4: Test overflow by setting this to a low value (e.g., 10).
#define LOG_MUTEX_WAIT_OPTION portMAX_DELAY
// #define LOG_MUTEX_WAIT_OPTION 10

// Amount of time a task should wait to submit a chunk to the logging queue:
// Part 4: Test overflow by setting this to a low value (e.g., 10).
#define LOG_QUEUE_WAIT_OPTION portMAX_DELAY
// #define LOG_QUEUE_WAIT_OPTION 10

// Length of the logging queue (in chunks/messages):
#define LOG_QUEUE_LEN_MSG 10

// Maximum length of a chunk in the logging queue:
#define LOG_CHUNK_MSG_LEN 10

// A logging chunk:
struct log_chunk {
  char msg[LOG_CHUNK_MSG_LEN];
  size_t len;
};

// ==== Shared Resources =======================================================

#define STACK_SIZE 500

// Logging mutex.
// Must be held while submitting chunks to the logging queue.
SemaphoreHandle_t mutex_log = 0;       // Mutex handle.
StaticSemaphore_t mutex_log_buf = {0}; // Mutex buffer.

// UART 2 complete semaphore.
// Indicates that UART 2 has completed a transmission.
SemaphoreHandle_t semph_uart2_tx_done = 0;       // Semaphore handle.
StaticSemaphore_t semph_uart2_tx_done_buf = {0}; // Semaphore buffer.

// Logging Queue.
// Holds all chunks that should be logged by the logging task.
// TODO Part 1: Create all the necessary datastructures for a queue that can hold up to
//              LOG_QUEUE_LEN_MSG values of type `struct log_chunk`.
QueueHandle_t queue_log = 0;       // Queue handle.
StaticQueue_t queue_log_buf = {0}; // Queue buffer.
uint8_t queue_log_storage[LOG_QUEUE_LEN_MSG * sizeof(struct log_chunk)];

// Logging overflow semaphore.
// Indicates that logging messages were dropped.
// TODO Part 4: Create a datastructures for a new "log overflow" semaphore
SemaphoreHandle_t semph_overflow = 0;       // Semaphore handle.
StaticSemaphore_t semph_overflow_buf = {0}; // Semaphore buffer.

// ==== Public Function ========================================================

/**
 * @brief Logging function.
 *
 * @param level logging level. Must be LOG_LEVEL_x where x is DBG,INF,WRN, or ERR.
 * @param fmt printf-style format string, followed by variables to insert.
 * @return 0 on success, non-zero otherwise.
 */
int rtos_logf(unsigned int level, char *fmt, ...) {

  // TODO Part 2: Only log/print if the level of the message is high enough. Otherwise
  //              return 0 immediately.
  if (level < LOG_LEVEL) {
    return 0;
  }
  int err = 0;

  // TODO Part 1: Lock the "logging mutex". Use the "mutex wait option" macro
  //              defined above as the wait option/timeout. If this function
  //              fails, abort by returning -1.
  // TODO Part 4: Also increment the overflow semaphore if this fails. Ignore
  //              any errors.
  if (xSemaphoreTake(mutex_log, LOG_MUTEX_WAIT_OPTION) != pdTRUE) {
    xSemaphoreGive(semph_overflow);
    return -1;
  }

  // TODO Part 3: Use printf() to print the following prefix:
  //                [xxxxxxxxxxxx] <AAA> "N":
  //              Where:
  //                x: Is the current HAL sys tick value, padded to 12 digits with zeros.
  //                A: Is the level of the log message (DBG/INF/WRN/ERR).
  //                N: Is the name of the task that generated the log message.
  //              For example:
  //                [000000030999] <INF> "MyFancyTask":
  const char *level_str;
  switch (level) {
    case LOG_LEVEL_DBG:
      level_str = "DBG";
      break;
    case LOG_LEVEL_INF:
      level_str = "INF";
      break;
    case LOG_LEVEL_WRN:
      level_str = "WRN";
      break;
    case LOG_LEVEL_ERR:
      level_str = "ERR";
      break;
    default:
      level_str = "UNK";
      break;
  }
  uint32_t tick = HAL_GetTick();
  const char *task_name = pcTaskGetName(0);
  printf("[%012" PRIu32 "] <%s> \"%s\": ", tick, level_str, task_name);

  // TODO Part 1: Print the log message using vprintf.
  va_list args;
  va_start(args, fmt);
  err = vprintf(fmt, args);
  va_end(args);

  // Flush stdout:
  fflush(stdout);

  // TODO Part 1: Unlock the mutex again.
  xSemaphoreGive(mutex_log);

  return 0;
}

// ==== Write Callback =========================================================

int _write(int file, char *ptr, int len) {
  (void)file;

  // Number of characters that still need to be sent:
  int len_left = len;

  // Keep pushing chunks to the queue until all the data has been
  // has been sent:
  while (len_left > 0) {

    // New (empty) chunk:
    struct log_chunk chunk = {0};

    // TODO Part 1: Decide how many bytes to send with this chunk. You always want to
    //              send as many bytes as possible, but a single chunk cannot hold
    //              more than LOG_CHUNK_MSG_LEN characters.
    //              Set the "len" field of the chunk to this value.
    if (len_left > LOG_CHUNK_MSG_LEN) {
      chunk.len = LOG_CHUNK_MSG_LEN;
    } else {
      chunk.len = len_left;
    }

    // TODO Part 1: Copy that number of bytes into the "msg" member of the
    //              current chunk.
    memcpy(&chunk.msg, ptr, chunk.len);

    // TODO Part 1: Push this chunk into the queue. Use the "queue wait option" macro
    //              defined above for the wait option. If this fails, return -1.
    // TODO Part 4: Also increment the overflow semaphore if this fails.
    if (xQueueSend(queue_log, &chunk, LOG_QUEUE_WAIT_OPTION) != pdTRUE) {
      xSemaphoreGive(semph_overflow);
      return -1;
    }

    // Advance ptr and reduce count of characters left to send:
    ptr += chunk.len;
    len_left -= chunk.len;
  }

  return len;
}

// ==== UART Callback ==========================================================

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart) {
  if (huart == &huart2) {
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    xSemaphoreGiveFromISR(semph_uart2_tx_done, &xHigherPriorityTaskWoken);
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
  }
}

// ==== Logging Task =========================================================


TaskHandle_t task_log = 0;              // Task handle.
StaticTask_t task_log_tcb = {0};        // Task control block.
StackType_t task_log_stack[STACK_SIZE]; // Task stack.

void task_log_entry(void *args) {
  UNUSED(args);

  while (1) {
    struct log_chunk chunk;

    // TODO Part 1: Receive the next chunk from the queue. Wait indefinitely if
    //              required. If an error occurs, continue to the next loop
    //              iteration.
    if (xQueueReceive(queue_log, &chunk, portMAX_DELAY) != pdTRUE) {
      continue;
    }

    // Part 4: Add 30-tick delay to test overflow
    // vTaskDelay(30);

    // TODO Part 1: Transmit the contents of the chunk via UART using HAL_UART_Transmit_IT.
    //
    //              If the HAL_UART_Transmit_IT succeeded, wait for the transmission to be completed
    //              using your semaphore and a timeout of "10 * chunk.len". If this times out, abort the
    //              transmission using HAL_UART_AbortTransmit_IT().
    //
    //              To show the transmission process in the tracer, you can add an event marker:
    //              tband_evtmarker_begin(1, "tx");
    //              // Start UART transmit...
    //              // Wait for semaphore...
    //              tband_evtmarker_end(1);
    //
    tband_evtmarker_begin(1, "tx");
    if (HAL_UART_Transmit_IT(&huart2, (uint8_t *)&chunk.msg, chunk.len) == HAL_OK) {
      if (xSemaphoreTake(semph_uart2_tx_done, 10 * chunk.len) != pdTRUE) {
        HAL_UART_AbortTransmit_IT(&huart2);
      }
      tband_evtmarker_end(1);
    }

    // TODO Part 4: Check the state of your "overflow" semaphore (without blocking/waiting!)
    //              by attempting to decrement it. If this successful, print a message that warns
    //              the developer that some logging messages were lost. Note that you should not use
    //              rtos_logf/LOG_WRN to do so! The queue was already overloaded and we don't want this
    //              message to be lost! Instead, send it directly using HAL_UART_Transmit_IT and your
    //              semaphore.
    //
    //              If you want, you can mark the overflow in the tracer using a marker:
    //              tband_evtmarker(2, "overflow");
    if (xSemaphoreTake(semph_overflow, 0) == pdTRUE) {
      const char overflow_msg[] = "\nOverflow warn: Some log messages lost!\r\n";
      tband_evtmarker(2, "overflow");
      if (HAL_UART_Transmit_IT(&huart2, (uint8_t *)overflow_msg, sizeof(overflow_msg) - 1) == HAL_OK) {
        if (xSemaphoreTake(semph_uart2_tx_done, 10 * (sizeof(overflow_msg) - 1)) != pdTRUE) {
          HAL_UART_AbortTransmit_IT(&huart2);
        }
      }
    }
  }
}

/**
 * @brief Initialize the logging system.
 *
 * @return 0 on success, non-zero otherwise.
 */
int rtos_logf_init(void) {

  // === Logging Task ===
  task_log = xTaskCreateStatic(task_log_entry, // Function that implements the task.
                               "log",          // Text name for the task.
                               STACK_SIZE,     // Number of indexes in the stack array.
                               0,              // Parameter passed into the task.
                               1,              // Priority at which the task is created.
                               task_log_stack, // Array to use as the task's stack.
                               &task_log_tcb); // Variable to hold the task's TCB.

  if (task_log == 0) return 1; // Check for error.

  // === Logging Mutex ===
  mutex_log = xSemaphoreCreateMutexStatic(&mutex_log_buf);
  if (mutex_log == 0) return 1;
  // Name mutex for tracer:
  tband_freertos_mutex_name(mutex_log, "mutex_uart");

  // === UART2 done semaphore ===
  semph_uart2_tx_done =
      xSemaphoreCreateCountingStatic(1,                         // Maximum count.
                                     0,                         // Initial count.
                                     &semph_uart2_tx_done_buf); // Variable to hold semaphore's buffer.

  if (semph_uart2_tx_done == 0) return 1; // Check for error
  tband_freertos_counting_semaphore_name(semph_uart2_tx_done, "semph_uart2_tx_done");

  // === Logging Overflow Semaphore ===

  // TODO Part 4: Initialize your overflow semaphore with an initial count of 0 and maximum count of 1.
  semph_overflow =
      xSemaphoreCreateCountingStatic(1,                    // Maximum count.
                                     0,                    // Initial count.
                                     &semph_overflow_buf); // Variable to hold semaphore's buffer.

  // TODO Part 1: Initialize your queue.
  queue_log = xQueueCreateStatic(LOG_QUEUE_LEN_MSG,                  // Maximum number of items in the queue.
                                 sizeof(struct log_chunk),        // Size of each item.
                                 queue_log_storage,               // Storage for the items.
                                 &queue_log_buf);                // Variable to hold the queue's buffer.

  // TODO: Give the queue a name in tonbandgerät using the function
  //       `tband_freertos_queue_name(queue_handle, "name");
  tband_freertos_queue_name(queue_log, "queue_log");
  return 0;
}
