/**
 * @file utils.h
 * @brief Utilities to fill input vectors & check results.
 * @author Philipp Schilk, 2023
 */
#ifndef UTILS_H_
#define UTILS_H_

#include "main.h"

void fill_u8_vec(uint8_t *vec, size_t len);
void check_sum_u8(uint8_t *vec1, uint8_t *vec2, uint8_t *result, size_t len, char *name);
void check_satadd_i8(int8_t *vec1, int8_t scalar, int8_t *result, size_t len, char *name);

#endif /* UTILS_H_ */
