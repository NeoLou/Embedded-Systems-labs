/**
 * @file task_game2.h
 * @brief FreeRTOS task to run "racing" game.
 * @author Philipp Schilk, 2024
 */
#ifndef TASK_GAME2_H_
#define TASK_GAME2_H_

#include "FreeRTOS.h"
#include "queue.h"

/**
 * @brief Initial setup for game task 2.
 *
 * @return 0 if successful, non-zero otherwise
 */
int task_game2_setup(void);

// TODO: Provide an external declaration of your queue's handle.
extern QueueHandle_t task_game2_queue;

#endif /* TASK_GAME2_H_ */
