/**
 * @file golf.h
 * @brief LED Matrix golf game.
 * @author Philipp Schilk, 2023
 */
#ifndef GOLF_H_
#define GOLF_H_

#include "task_imu.h"

void golf_update(struct imu_sample *sample);

#endif /* GOLF_H_ */
