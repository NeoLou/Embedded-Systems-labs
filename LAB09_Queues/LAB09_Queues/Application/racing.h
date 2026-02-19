/**
 * @file racing.h
 * @brief UART Racing Game.
 * @author Philipp Schilk, 2023
 */
#ifndef RACING_H_
#define RACING_H_

#include "task_imu.h"

void racing_reset(void);

void racing_update(struct imu_sample *sample);

#endif /* RACING_H_ */
