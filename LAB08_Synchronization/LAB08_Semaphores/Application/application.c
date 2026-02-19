/**
 * @file application.c
 * @brief Sempahores task.
 * @author Philipp Schilk, 2024
 */

#include "application.h"

#include "main.h"

#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"
#include "tband.h"
#include "timers.h"

// ==== Static Variables =======================================================

#define STACK_SIZE 200

TaskHandle_t task_btn = 0;              // Task handle.
StaticTask_t task_btn_tcb = {0};        // Task control block.
StackType_t task_btn_stack[STACK_SIZE]; // Task stack.

TaskHandle_t task_led = 0;              // Task handle.
StaticTask_t task_led_tcb = {0};        // Task control block.
StackType_t task_led_stack[STACK_SIZE]; // Task stack.

// TODO Part 1.a: Create a new static sempahore buffer and handle
StaticSemaphore_t semph_buffer;
SemaphoreHandle_t semph_handle = 0;

// TODO Part 3: Create a new static timer buffer and handle
StaticTimer_t timer_buffer;
TimerHandle_t timer_handle = 0;

// ==== Task Button ============================================================

void task_btn_entry(void *args) {
  UNUSED(args);

  // Inform tonbandgeraet that the RTOS has started running:
  tband_freertos_scheduler_started();

  // TODO Part 1.b: Name the Tonbandgerät event marker with id 0 "Button L Press":
  tband_evtmarker_name(0, "Button L Press");

  while (1) {
    // Wait for the "LEFT" button to be pressed:
    while (HAL_GPIO_ReadPin(BTN_L_GPIO_Port, BTN_L_Pin) != GPIO_PIN_RESET) {
      vTaskDelay(pdMS_TO_TICKS(50));
    }

    // TODO Part 1.b: Generate a button-pressed event marker
    tband_evtmarker(0, "Pressed!");

    // TODO Part 1.a: Increment the LED semaphore.
    //
    //                We can safely ignore the return value of this call: It only
    //                fails if the semaphore is already at its maximum count, in
    //                which case the LED thread simply has not gotten to toggling
    //                the LED yet.
    xSemaphoreGive(semph_handle);

    // Wait for the "LEFT" button to be released again:
    while (HAL_GPIO_ReadPin(BTN_L_GPIO_Port, BTN_L_Pin) != GPIO_PIN_SET) {
      vTaskDelay(pdMS_TO_TICKS(50));
    }
  }
}

// ==== Task LED ============================================================

void task_led_entry(void *args) {
  UNUSED(args);

  // TODO Part 1.a: In an infinite loop:
  //                - Decrement the LED semaphore, waiting as long as required. If this
  //                  returns an error, continue to the next loop iteration.
  //                - Toggle LED1.
  while (1) {
    // Wait indefinitely until we can take the semaphore
    if (xSemaphoreTake(semph_handle, portMAX_DELAY) == pdTRUE) {
      // Toggle LED1
      HAL_GPIO_TogglePin(LED1_GPIO_Port, LED1_Pin);
    }
  }
}

// ==== GPIO Interrupt =========================================================

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {
  if (GPIO_Pin == BTN_R_Pin) {
    // TODO Part 2: Increment the LED semaphore.
    //              We can safely ignore the return value of this call: It only
    //              fails if the semaphore is already at its maximum count, in
    //              which case the LED thread simply has not gotten to toggling
    //              the LED yet.
    //
    //              Note that because this function is called from an interrupt
    //              handler, we cannot use the normal semaphore api, and instead
    //              have to use the dedicated "FromISR" variant. This variant
    //
    //              This variant takes a second parameter that indicates if
    //              incrementing the semaphore caused a higher priority task
    //              to become ready to execute. This value needs to be given
    //              to `portYIELD_FROM_ISR`, which will initiate a context
    //              switch after the ISR has finished if this is the case.
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    xSemaphoreGiveFromISR(semph_handle, &xHigherPriorityTaskWoken);
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
  }
}

// ==== TIMER ==================================================================

// TODO Part 3: Implement a timer callback function. It must have the following signature:
//                 void my_callback( TimerHandle_t xTimer );
//
//              Inside, increment the LED semaphore.
//              We can safely ignore the return value of this call: It only
//              fails if the semaphore is already at its maximum count, in
//              which case the LED thread simply has not gotten to toggling
//              the LED yet.
void my_callback(TimerHandle_t xTimer) {
  xSemaphoreGive(semph_handle);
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

  // Create task btn:
  task_btn = xTaskCreateStatic(task_btn_entry, // Function that implements the task.
                               "task_btn",     // Text name for the task.
                               STACK_SIZE,     // Number of indexes in the stack array.
                               0,              // Parameter passed into the task.
                               2,              // Priority at which the task is created.
                               task_btn_stack, // Array to use as the task's stack.
                               &task_btn_tcb); // Variable to hold the task's TCB.

  // Check for error:
  if (task_btn == 0) return 1;

  // Create task led:
  task_led = xTaskCreateStatic(task_led_entry, // Function that implements the task.
                               "task_led",     // Text name for the task.
                               STACK_SIZE,     // Number of indexes in the stack array.
                               0,              // Parameter passed into the task.
                               2,              // Priority at which the task is created.
                               task_led_stack, // Array to use as the task's stack.
                               &task_led_tcb); // Variable to hold the task's TCB.

  // Check for error:
  if (task_led == 0) return 1;

  // TODO Part 1.a: Create your semaphore. Configure it with a maximum count of 10
  //                and an initinal count of 0. Remember to check if the semaphore
  //                was created successfully!
  //
  //                If you wish, you can name your semaphore in the tonbandgeraet
  //                tracer output, by calling:
  //
  //                tband_freertos_counting_semaphore_name(semph_handle, "my_name");
  semph_handle = xSemaphoreCreateCountingStatic(10, 0, &semph_buffer);

  // TODO Part 2: Name the external button interrupt with ID 7
  tband_isr_name(7, "Button R Interrupt");

  // TODO Part 3: Create your timer. Remember to check if the semaphore was
  //              created successfully! Please use the following settings:
  //                - A sensible name.
  //                - A period of 2000ms.
  //                - Enable auto-reloading.
  //                - An ID of 0 (unused).
  //                - The callback you defined above.
  timer_handle = xTimerCreateStatic("LED Timer",               // Text name for the timer.
                                    pdMS_TO_TICKS(2000),      // Timer period in ticks.
                                    pdTRUE,                   // Enable auto-reload.
                                    (void *)0,                // Timer ID (unused).
                                    my_callback,              // Callback function.
                                    &timer_buffer);           // Static timer buffer.

  // TODO Part 3: Start your timer. Check the return value for errors!
  if (xTimerStart(timer_handle, 0) != pdPASS) {
    return 1;
  }

  // Start the FreeRTOS scheduler to allow tasks to run:
  vTaskStartScheduler(); // never returns
  return 0;
}
