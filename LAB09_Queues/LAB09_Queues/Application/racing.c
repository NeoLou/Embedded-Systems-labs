/**
 * @file racing.c
 * @brief UART Racing Game.
 * @author Philipp Schilk, 2023
 */
#include "racing.h"
#include "main.h"
#include "rtos_uart.h"
#include "task_imu.h"
#include <stdio.h>
#include <string.h>

// ==== State ==================================================================

#define COURSE_WIDTH  30
#define COURSE_HEIGHT 5

uint32_t course_obstacles[COURSE_HEIGHT];
size_t car_y;

unsigned int score = 0;
unsigned int best = 0;

// ==== Rendering ==============================================================

#define LEN_CLR         (7)
#define LEN_COURSE_LINE (COURSE_WIDTH + 4)
#define LEN_COURSE      (LEN_COURSE_LINE * COURSE_HEIGHT)
#define LEN_STATUS      LEN_COURSE_LINE
#define TOTAL_LEN       (LEN_CLR + LEN_COURSE + LEN_STATUS)

char render_buf[TOTAL_LEN];

#define BUFFER_POS(_x_, _y_) (LEN_CLR + (LEN_COURSE_LINE) * (COURSE_HEIGHT - 1 - (_y_)) + (_x_) + 1)
static void render(void) {

  // Render car:
  render_buf[BUFFER_POS(0, car_y)] = '>';

  // Render obstacles:
  for (size_t y = 0; y < COURSE_HEIGHT; y++) {
    for (size_t x = 0; x < COURSE_WIDTH; x++) {
      if (course_obstacles[y] & (0x1 << x)) {
        render_buf[BUFFER_POS(x, y)] = '#';
      }
    }
  }

  // Render status bar:
  snprintf(render_buf + LEN_CLR + LEN_COURSE, LEN_COURSE_LINE, "Score: %8u Best: %8u\r\n", score, best);

  rtos_uart2_transmit((uint8_t *)render_buf, TOTAL_LEN, 100);

  // Clear course:
  for (size_t x = 0; x < COURSE_WIDTH; x++) {
    for (size_t y = 0; y < COURSE_HEIGHT; y++) {
      render_buf[BUFFER_POS(x, y)] = ' ';
    }
  }

  // Clear status bar:
  for (size_t x = 0; x < COURSE_WIDTH; x++) {
    render_buf[BUFFER_POS(x, -1)] = ' '; // Very hacky.
  }
}

void reset_render_buf(void) {
  // Reset buffer:
  for (size_t i = 0; i < TOTAL_LEN; i++) {
    render_buf[i] = ' ';
  }

  size_t idx = 0;

  // Clear:
  char clr[] = "\033[2J\033[H";
  memcpy(render_buf, clr, LEN_CLR);
  idx += LEN_CLR;

  // Course Start/stop + newlines:
  for (size_t i = 0; i < COURSE_HEIGHT; i++) {
    render_buf[idx] = '|';
    render_buf[idx + COURSE_WIDTH + 1] = '|';
    render_buf[idx + COURSE_WIDTH + 2] = '\r';
    render_buf[idx + COURSE_WIDTH + 3] = '\n';
    idx += LEN_COURSE_LINE;
  }
}

// ==== Update =================================================================

void racing_reset(void) {

  // Seed random number gen:
  uint32_t rng;
  HAL_RNG_GenerateRandomNumber(&hrng, &rng);
  srand(rng);

  // Reset render buffer:
  reset_render_buf();
}

static void update_car_pos(struct imu_sample *sample) {

  // Invert accelerometer readings to have them allign with the x/y definition of the game:
  sample->acc_y *= -1;

  // Saturate accelerometer readings at +/- 3000LSBs, then offset to 0-6000LSBs
  const int32_t acc_lim = 3000;
  if (sample->acc_y > acc_lim) sample->acc_y = acc_lim;
  if (sample->acc_y < -acc_lim) sample->acc_y = -acc_lim;
  sample->acc_y += acc_lim;

  // Convert to y coord:
  car_y = (sample->acc_y) * COURSE_HEIGHT / (acc_lim * 2 + 1);
}

static void update_obstacles(void) {
  for (size_t i = 0; i < COURSE_HEIGHT; i++) {
    course_obstacles[i] = course_obstacles[i] >> 1;
  }

  static unsigned int updates_since_obstacle = 0;
  updates_since_obstacle += 1;
  if (updates_since_obstacle > 2) {

    if (rand() % 10 > 7) {
      // New obstacle!
      updates_since_obstacle = 0;

      // Pick type:
      switch (rand() % 3) {
        case 0:
          // Random 1-wide boulder:
          course_obstacles[rand() % COURSE_HEIGHT] |= (0x1 << (COURSE_WIDTH - 1));
          break;

        case 1:;
          // Random 3-wide boulder:
          size_t b3_y = rand() % (COURSE_HEIGHT - 2);
          course_obstacles[b3_y + 0] |= (0x1 << (COURSE_WIDTH - 1));
          course_obstacles[b3_y + 1] |= (0x1 << (COURSE_WIDTH - 1));
          course_obstacles[b3_y + 2] |= (0x1 << (COURSE_WIDTH - 1));
          break;

        case 2:
        default:;
          // Gate:
          course_obstacles[0] |= (0x1 << (COURSE_WIDTH - 1));
          course_obstacles[COURSE_HEIGHT - 1] |= (0x1 << (COURSE_WIDTH - 1));
          break;
      }
    }
  }
}

static void check_collision(void) {
  if (course_obstacles[car_y] & 0x1) {
    // Collision!
    score = 0;
    for (size_t y = 0; y < COURSE_HEIGHT; y++) {
      course_obstacles[y] = 0;
    }
  }
}

void racing_update(struct imu_sample *sample) {

  // Only update every 6 samples to avoid too much glitchyness:
  static unsigned int update_cnt = 0;
  update_cnt = (update_cnt + 1) % 6;
  if (update_cnt != 0) {
    return;
  }

  update_car_pos(sample);
  update_obstacles();
  check_collision();

  score++;
  if (score > best) {
    best = score;
  }

  render();
}
