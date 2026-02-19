/**
 * @file utils.h
 * @brief Utilities to fill input vectors & check results.
 * @author Philipp Schilk, 2023
 */

#include "utils.h"
#include "inttypes.h"
#include <stdio.h>

void fill_u8_vec(uint8_t *vec, size_t len) {
  uint32_t val = 0;
  HAL_RNG_GenerateRandomNumber(&hrng, &val);
  if (val == 0) {
    val = 1;
  }
  for (size_t i = 0; i < len; i++) {
    unsigned int lsb = val & 1u;
    val >>= 1;
    if (lsb) {
      val ^= 0xB400u;
    }
    vec[i] = val & 0xff;
  }
}

void check_sum_u8(uint8_t *vec1, uint8_t *vec2, uint8_t *result, size_t len, char *name) {

  for (uint32_t i = 0; i < len; i++) {
    if (result[i] != (uint8_t)(vec1[i] + vec2[i])) {
      printf("ERROR: %s did not provide the correct output. First error at index 0x%" PRIx32 ":\r\n", name, i);
      printf("vec1[0x%" PRIx32 "]= %" PRIu32 ", ", i, (uint32_t)vec1[i]);
      printf("vec2[0x%" PRIx32 "]= %" PRIu32 ", ", i, (uint32_t)vec2[i]);
      printf("result[0x%" PRIx32 "]= %" PRIu32 ", ", i, (uint32_t)result[i]);
      printf("Expected result: %" PRIu32 "\r\n", (uint32_t)(vec1[i] + vec2[i]));
      break;
    }
  }
}

void check_satadd_i8(int8_t *vec1, int8_t scalar, int8_t *result, size_t len, char *name) {

  for (uint32_t i = 0; i < len; i++) {

    // Note: This Performs the calculation at 32 bits of resolution and saturates the result if does not fit into an
    // int8_t. You should implement this without 32 bit variables ;) !
    int32_t expected_result = ((int32_t)vec1[i]) + ((int32_t)scalar);
    if (expected_result > 127) expected_result = 127;
    if (expected_result < -128) expected_result = -128;

    if (result[i] != (int8_t)expected_result) {
      printf("ERROR: %s did not provide the correct output. First error at index 0x%" PRIx32 ":\r\n", name, i);
      printf("vec1[0x%" PRIx32 "]= %" PRIi32 ", ", i, (int32_t)vec1[i]);
      printf("scalar = %" PRIu32 ", ", (uint32_t)scalar);
      printf("result[0x%" PRIx32 "]= %" PRIi32 ", ", i, (int32_t)result[i]);
      printf("Expected result: %" PRIi32 "\r\n", expected_result);
      break;
    }
  }
}
