/**
 * @file golf.c
 * @brief LED Matrix golf game.
 * @author Philipp Schilk, 2023
 */
#include "golf.h"
#include "rtos_spi.h"

// ==== State ==================================================================

float ball_x = 2.5;
float ball_y = 1.5;

float ball_v_x = 0;
float ball_v_y = 0;

uint8_t goal_x = 3;
uint8_t goal_y = 2;

// ==== Utils ==================================================================

static void update_matrix(uint32_t red, uint32_t green) {
  // Construct 3 byte buffer:
  uint8_t buf[] = {
      red >> 4,
      (red & 0xF) << 4 | (green >> 8),
      green & 0xff,
  };

  // Transmit:
  rtos_spi2_transmit(MATRIX_RCK_GPIO_Port, MATRIX_RCK_Pin, buf, 3, 20);
}

// ==== Update =================================================================

static void golf_update_ball_position(struct imu_sample *sample) {
  // === Update ball velocity: ===

  // Invert accelerometer readings to have them allign with the x/y definition of the game:
  sample->acc_x *= -1;
  sample->acc_y *= -1;

  // Saturate accelerometer readings at +/- 3000LSBs:
  const int32_t acc_lim = 3000;
  if (sample->acc_x > acc_lim) sample->acc_x = acc_lim;
  if (sample->acc_x < -acc_lim) sample->acc_x = -acc_lim;
  if (sample->acc_y > acc_lim) sample->acc_y = acc_lim;
  if (sample->acc_y < -acc_lim) sample->acc_y = -acc_lim;

  // Add dead-zone:
  const int32_t acc_deadzone = 200;
  if (sample->acc_x < acc_deadzone && sample->acc_x > -acc_deadzone) sample->acc_x = 0;
  if (sample->acc_y < acc_deadzone && sample->acc_y > -acc_deadzone) sample->acc_y = 0;

  ball_v_x += sample->acc_x / 40000.0;
  ball_v_y += sample->acc_y / 40000.0;

  // Saturate velocity at +/- 0.5:
  float v_lim = 0.5;
  if (ball_v_x > v_lim) ball_v_x = v_lim;
  if (ball_v_x < -v_lim) ball_v_x = -v_lim;
  if (ball_v_y > v_lim) ball_v_y = v_lim;
  if (ball_v_y < -v_lim) ball_v_y = -v_lim;

  // === Update ball position: ===

  ball_x += ball_v_x;
  if (ball_x >= 3.99) {
    ball_x = 3.99;
    if (ball_v_x > 0) {
      ball_v_x = 0;
    }
  }
  if (ball_x <= 0) {
    ball_x = 0;
    if (ball_v_x < 0) {
      ball_v_x = 0;
    }
  }

  ball_y += ball_v_y;
  if (ball_y >= 2.99) {
    ball_y = 2.99;
    if (ball_v_y > 0) {
      ball_v_y = 0;
    }
  }
  if (ball_y <= 0) {
    ball_y = 0;
    if (ball_v_y < 0) {
      ball_v_y = 0;
    }
  }
}

#define DISPLAY_OFFSET(_x_, _y_) ((_x_) + 4 * (_y_))

void golf_update(struct imu_sample *sample) {
  golf_update_ball_position(sample);

  uint8_t ball_x_rounded = (uint8_t)ball_x;
  uint8_t ball_y_rounded = (uint8_t)ball_y;

  if (ball_x_rounded == goal_x && ball_y_rounded == goal_y) {
    // Goal. Generate new goal.
    // Use accelerometer LSBs as source of entropy:
    goal_x = ((uint16_t)sample->acc_z) % 4;
    goal_y = ((uint16_t)sample->acc_x) % 3;
  }

  // Render:
  uint32_t g = 0x1 << (DISPLAY_OFFSET(ball_x_rounded, ball_y_rounded));
  uint32_t r = 0x1 << (DISPLAY_OFFSET(goal_x, goal_y));
  update_matrix(r, g);
}
