/*
 * @file simd.c
 * @brief SIMD Exercise.
 * @author Philipp Schilk, 2023
 */
#include "simd.h"

#include <inttypes.h>
#include <stdio.h>

#include "utils.h"

void sum_u8_vectors(const uint8_t *vec1, const uint8_t *vec2, uint8_t *result, size_t len);
void sum_u8_vectors_simd(const uint8_t *vec1, const uint8_t *vec2, uint8_t *result, size_t len);
void satadd_i8_vector(const int8_t *vec1, const int8_t scalar, int8_t *result, size_t len);
void satadd_i8_vector_simd(const int8_t *vec1, const int8_t scalar, int8_t *result, size_t len);

// Input length:
#define LEN 4000

//     _____  _    ____  _  __
//    |_   _|/ \  / ___|| |/ /
// ==   | | / _ \ \___ \| ' /  =================================================
// ==   | |/ ___ \ ___) | . \  =================================================
//      |_/_/   \_\____/|_|\_|
//

void task(void) {
  uint8_t vec1[LEN];
  uint8_t vec2[LEN];
  uint8_t result1_u8[LEN] = {0};
  uint8_t result2_u8[LEN] = {0};
  int8_t result1_i8[LEN] = {0};
  int8_t result2_i8[LEN] = {0};

  // ==== PART 1: ==============================================================
  printf("\r\n=== i8 Vector Addition ===\r\n");

  // Generate random input data:
  fill_u8_vec(vec1, LEN);
  fill_u8_vec(vec2, LEN);

  // Sum using both functions:
  sum_u8_vectors(vec1, vec2, result1_u8, LEN);
  sum_u8_vectors_simd(vec1, vec2, result2_u8, LEN);

  // Check result:
  check_sum_u8(vec1, vec2, result1_u8, LEN, "sum_u8_vectors()");
  check_sum_u8(vec1, vec2, result2_u8, LEN, "sum_u8_vectors_simd()");

  // ==== PART 2: ==============================================================

  // TODO PART 2: Remove this infinite loop.
  // while (1) {
  // }

  printf("\r\n=== Saturating i8 Vector+Scalar Addition ===\r\n");

  // Generate random input data:
  fill_u8_vec(vec1, LEN);

  satadd_i8_vector((int8_t *)vec1, -20, result1_i8, LEN);
  satadd_i8_vector_simd((int8_t *)vec1, -20, result2_i8, LEN);

  // Check result:
  check_satadd_i8((int8_t *)vec1, -20, result1_i8, LEN, "satadd_i8_vectors()");
  check_satadd_i8((int8_t *)vec1, -20, result2_i8, LEN, "satadd_i8_vectors_simd()");

  while (1) {
  }
}

//     ____            _     _        _       _     _
//    |  _ \ __ _ _ __| |_  / |_     / \   __| | __| |
// == | |_) / _` | '__| __| | (_)   / _ \ / _` |/ _` | =========================
// == |  __/ (_| | |  | |_  | |_   / ___ \ (_| | (_| | =========================
//    |_|   \__,_|_|   \__| |_(_) /_/   \_\__,_|\__,_|
//

/**
 * @brief Calculate the element-wise sum of two u8 vector.
 *
 * @param vec1 input vector 1.
 * @param vec2 input vector 2.
 * @param result vector to hold result.
 * @param len length of vec1, vec2, result.
 */
void sum_u8_vectors(const uint8_t *vec1, const uint8_t *vec2, uint8_t *result, size_t len) {

  // Initial time:
  uint32_t start = DWT->CYCCNT;

  // TODO PART 1: Implement the vector summation. Sum 'vec1' and 'vec2' element-by-element
  //              and store the result in 'result'.
  for (size_t i = 0; i < len; i++) {
    result[i] = vec1[i] + vec2[i];
  }

  // Time when processing finished:
  uint32_t stop = DWT->CYCCNT;

  // Print duration:
  printf("sum_u8_vectors:                          %" PRIu32 " cycles\r\n", stop - start);
}

/**
 * @brief Calculate the element-wise sum of two u8 vector using SIMD instructions.
 *
 * @param vec1 input vector 1.
 * @param vec2 input vector 2.
 * @param result vector to hold result.
 * @param len length of vec1, vec2, result. Must be a multiple of four.
 */
void sum_u8_vectors_simd(const uint8_t *vec1, const uint8_t *vec2, uint8_t *result, size_t len) {

  // Initial time:
  uint32_t start_packing = DWT->CYCCNT;

  // Pack vec1 and vec2 into vec1_packed and vec2_packed respectively.
  //
  // For example:
  //                     31     24 23     16 15      8 7       0
  //                    +---------+---------+---------+---------+
  //   vec1_packed[0] = | vec1[3] | vec1[2] | vec1[1] | vec1[0] |
  //                    +---------+---------+---------+---------+
  //
  uint32_t vec1_packed[len / 4];
  uint32_t vec2_packed[len / 4];
  for (size_t i = 0; i < len; i += 4) {
    vec1_packed[i / 4] = (vec1[i + 0] | vec1[i + 1] << (8 * 1) | vec1[i + 2] << (8 * 2) | vec1[i + 3] << (8 * 3));
    vec2_packed[i / 4] = (vec2[i + 0] | vec2[i + 1] << (8 * 1) | vec2[i + 2] << (8 * 2) | vec2[i + 3] << (8 * 3));
  }

  // Vector for the packed result:
  uint32_t result_packed[len / 4];

  // Time when starting procesing:
  uint32_t start_sum = DWT->CYCCNT;

  // TODO PART 1: The vectors 'vec1' and 'vec2' have been packed into 'vec1_packed' and 'vec2_packed'
  //              in groups of four. Implement the vector summation using a loop containing an
  //              inline assembly block making use of the sadd8 SIMD instruction. Store the result in
  //              'result_packed'
  //
  ///             Hint: you can assume that len is a mutliple of four.
  for (size_t i = 0; i < len / 4; i++) {
    __asm__ volatile (
        "sadd8 %0, %1, %2\n"
        : "=r" (result_packed[i])
        : "r" (vec1_packed[i]), "r" (vec2_packed[i])
    );
  }

  // Time when procesing finished:
  uint32_t stop_sum = DWT->CYCCNT;

  // TODO PART 1: Unpack the result from 'result_packed' into 'result', seperating the
  //              four bytes in each packed result.
  //
  ///             Hint: you can assume that len is a mutliple of four.
  for (size_t i = 0; i < len; i += 4) {
    result[i + 0] = (uint8_t)(result_packed[i / 4] & 0xFF);
    result[i + 1] = (uint8_t)((result_packed[i / 4] >> 8) & 0xFF);
    result[i + 2] = (uint8_t)((result_packed[i / 4] >> 16) & 0xFF);
    result[i + 3] = (uint8_t)((result_packed[i / 4] >> 24) & 0xFF);
  }

  /// Time when unpacking is finsihed:
  uint32_t stop_packing = DWT->CYCCNT;

  // Print durations:
  printf("sum_u8_vectors_simd (without packing):   %" PRIu32 " cycles\r\n", stop_sum - start_sum);
  printf("sum_u8_vectors_simd (with packing):      %" PRIu32 " cycles\r\n", stop_packing - start_packing);
}

//     ____            _     ____      ____        _      _       _     _
//    |  _ \ __ _ _ __| |_  |___ \ _  / ___|  __ _| |_   / \   __| | __| |
// == | |_) / _` | '__| __|   __) (_) \___ \ / _` | __| / _ \ / _` |/ _` | =====
// == |  __/ (_| | |  | |_   / __/ _   ___) | (_| | |_ / ___ \ (_| | (_| | =====
//    |_|   \__,_|_|   \__| |_____(_) |____/ \__,_|\__/_/   \_\__,_|\__,_|

/**
 * @brief Calculate the saturating vector-scalar sum of an i8 vector and i8 scalar.
 *
 * @param vec1 input vector 1.
 * @param scalar input scalar.
 * @param result vector to hold result.
 * @param len length of vec1 and result.
 */
void satadd_i8_vector(const int8_t *vec1, const int8_t scalar, int8_t *result, size_t len) {

  // Initial time:
  uint32_t start = DWT->CYCCNT;

  // TODO Part 2: Add the value 'scalar' to each element in 'vec1'. Instead of over- or underflowing,
  //              have the results saturate at -128 or 127 if they fall outside the representable
  //              range of an 8-bit variable. For example, if the '+|' operator represents saturing
  //              addition:
  //                  1   +|  1     =    2
  //                  120 +| 50     =  127
  //                  0   +| (-200) = -128
  //
  // Hint:        You can check if a + b would overflow, by checking if (a > 0 && b > (127 - a).
  // Hint:        You can check if a + b would underflow, by checking if (a < 0 && b < (-128 - a).
  for (size_t i = 0; i < len; i++) {
    if (scalar > 0 && vec1[i] > (127 - scalar)) {
      result[i] = 127;
    } else if (scalar < 0 && vec1[i] < (-128 - scalar)) {
      result[i] = -128;
    } else {
      result[i] = vec1[i] + scalar;
    }
  }

  // Time when finished processing:
  uint32_t stop = DWT->CYCCNT;

  // Print duration:
  printf("satadd_i8_vector:                        %" PRIu32 " cycles\r\n", stop - start);
}

/*
 * @brief Calculate the saturating vector-scalar sum of an i8 vector and i8 scalar using 
 *        SIMD instructions.
 *
 * @param vec1 input vector 1.
 * @param scalar input scalar.
 * @param result vector to hold result.
 * @param len length of vec1 and result.
 */
void satadd_i8_vector_simd(const int8_t *vec1, const int8_t scalar, int8_t *result, size_t len) {

  // Initial time:
  uint32_t start_packing = DWT->CYCCNT;

  // Pack vec1 into vec1_packed.
  //
  // for example:
  //                     31     24 23     16 15      8 7       0
  //                    +---------+---------+---------+---------+
  //   vec1_packed[0] = | vec1[3] | vec1[2] | vec1[1] | vec1[0] |
  //                    +---------+---------+---------+---------+
  //
  uint32_t vec1_packed[len / 4];
  uint8_t *vec1_u8 = (uint8_t *)vec1;
  for (size_t i = 0; i < len; i += 4) {
    vec1_packed[i / 4] =
        (vec1_u8[i + 0] | vec1_u8[i + 1] << (8 * 1) | vec1_u8[i + 2] << (8 * 2) | vec1_u8[i + 3] << (8 * 3));
  }

  // Pack scalar into scalar_packed:
  //
  //                     31     24 23     16 15      8 7       0
  //                    +---------+---------+---------+---------+
  //   scalar_packed =  |  scalar |  scalar |  scalar |  scalar |
  //                    +---------+---------+---------+---------+
  //
  uint8_t scalar_u8 = (uint8_t)scalar;
  uint32_t scalar_packed = scalar_u8 | scalar_u8 << 8 * 1 | scalar_u8 << 8 * 2 | scalar_u8 << 8 * 3;

  // Vector for the packed result:
  uint32_t result_packed[len / 4];

  // Time when starting procesing:
  uint32_t start_sum = DWT->CYCCNT;

  // TODO PART 2: The vectors 'vec1' and 'vec2' have been packed into 'vec1_packed' and 'vec2_packed'
  //              in groups of four. Implement a saturartign vector-scalar summation using a loop
  //              containing an inline assembly block making use of the QADD8 SIMD instruction.
  //              Store the result in 'result_packed'
  //
  ///             Hint: you can assume that len is a mutliple of four.
  for (size_t i = 0; i < len / 4; i++) {
    __asm__ volatile (
        "qadd8 %0, %1, %2\n"
        : "=r" (result_packed[i])
        : "r" (vec1_packed[i]), "r" (scalar_packed)
    );
  }

  // Time when procesing finished:
  uint32_t stop_sum = DWT->CYCCNT;

  // TODO PART 2: Unpack the result from 'result_packed' into 'result', seperating the
  //              four bytes in each packed result.
  //
  ///             Hint: you can assume that len is a mutliple of four.
  for (size_t i = 0; i < len; i += 4) {
    result[i + 0] = (uint8_t)(result_packed[i / 4] & 0xFF);
    result[i + 1] = (uint8_t)((result_packed[i / 4] >> 8) & 0xFF);
    result[i + 2] = (uint8_t)((result_packed[i / 4] >> 16) & 0xFF);
    result[i + 3] = (uint8_t)((result_packed[i / 4] >> 24) & 0xFF);
  }

  /// Time when unpacking is finsihed:
  uint32_t stop_packing = DWT->CYCCNT;

  // Print durations:
  printf("satadd_i8_vector_simd (without packing): %" PRIu32 " cycles\r\n", stop_sum - start_sum);
  printf("satadd_i8_vector_simd (with packing):    %" PRIu32 " cycles\r\n", stop_packing - start_packing);
}
