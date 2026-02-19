/**
 * @file task_game2.h
 * @brief FreeRTOS task to run "racing" game.
 * @author Philipp Schilk, 2024
 */
#include "task_game2.h"

#include "main.h"
#include "racing.h"
#include "task_imu.h"

#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"

// ==== Static Variables =======================================================

#define STACK_SIZE 1000

TaskHandle_t task_game2 = 0;              // Task handle.
StaticTask_t task_game2_tcb = {0};        // Task tcb.
StackType_t task_game2_stack[STACK_SIZE]; // Task stack.

#define GAME2_QUEUE_LEN 10
// TODO: Create all the necessary datastructures for a queue that can hold up to
//       GAME2_QUEUE_LEN values of type `struct imu_sample`.
QueueHandle_t task_game2_queue = 0;
StaticQueue_t task_game2_queue_buf = {0};
uint8_t task_game2_queue_storage[GAME2_QUEUE_LEN * sizeof(struct imu_sample)];

// ==== Entry Point ============================================================

static void task_game2_entry(void *args) {
  UNUSED(args);

  racing_reset();

  while (1) {
    struct imu_sample sample;

    // TODO: Receive a new IMU sample from the queue with an infinite timeout/wait option.
    //       Remember to check for errors! If something goes wrong, `continue` to the next
    //       loop iteration.
    int response = xQueueReceive(task_game2_queue, &sample, portMAX_DELAY);
    if (response != pdTRUE)
      continue;

    // Run the racing game:
    racing_update(&sample);
  }
}

// ==== Setup ==================================================================

/**
 * @brief Initial setup for game 2 task.
 *
 * @return 0 if successful, non-zero otherwise
 */
int task_game2_setup(void) {
  task_game2 = xTaskCreateStatic(task_game2_entry, // Function that implements the task.
                                 "game2",          // Text name for the task.
                                 STACK_SIZE,       // Number of indexes in the stack array.
                                 0,                // Parameter passed into the task.
                                 2,                // Priority at which the task is created.
                                 task_game2_stack, // Array to use as the task's stack.
                                 &task_game2_tcb); // Variable to hold the task's TCB.

  // Check for error:
  if (task_game2 == 0) return 1;

  // TODO: Initialize the queue. Remember to check for errors!
  task_game2_queue = xQueueCreateStatic(
      GAME2_QUEUE_LEN,                     // Maximum number of items the queue can hold.
      sizeof(struct imu_sample),           // Size of each item in the queue.
      task_game2_queue_storage,            // Buffer to hold the items.
      &task_game2_queue_buf);              // Variable to hold the queue's data structure.

  if (task_game2_queue == 0) return 2;

  // TODO: Give the queue a name in tonbandgerät using the function
  //       `tband_freertos_queue_name(queue_handle, "name");
  tband_freertos_queue_name(task_game2_queue, "game2_queue");

  return 0;
}
