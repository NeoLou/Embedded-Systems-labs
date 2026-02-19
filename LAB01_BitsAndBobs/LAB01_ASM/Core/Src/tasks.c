/**
 * @file tasks.c
 * @brief Assembly Tasks
 * @author Philipp Schilk, 2024
 *
 *   ____________________________
 *  < Keep Calm & Write Assembly >
 *   ----------------------------
 *          \   ^__^
 *           \  (oo)\_______
 *              (__)\       )\/\
 *                  ||----w |
 *                  ||     ||
 */
#include "tasks.h"
#include <stdint.h>

// ==== Exercise 01 ============================================================

uint32_t ex1_c(uint32_t a, uint32_t b, uint32_t c) {
  uint32_t result = (a + b) - c;
  return result;
}

uint32_t ex1_asm(uint32_t a, uint32_t b, uint32_t c) {
  // clang-format off
  uint32_t result;

  __asm volatile(
    // TODO Assembly:
    "ADD r4, %[inp_a], %[inp_b] \n\t"
    "SUB %[rslt], r4, %[inp_c] \n\t"
    // Outputs:
    : [rslt] "=r" (result)
    // Inputs:
    : [inp_a] "r" (a), [inp_b] "r" (b), [inp_c] "r" (c)
    // Clobbers:
    : "r4", "r5", "r6"
  );

  return result;
  // clang-format on
}

int test_ex1(void) {
  uint32_t rslt_asm, rslt_c;

  rslt_asm = ex1_asm(2, 2, 3);
  ASSERT_EQUAL(rslt_asm, 1);

  rslt_asm = ex1_asm(1, 2, 3);
  ASSERT_EQUAL(rslt_asm, 0);

  rslt_asm = ex1_asm(100, 200, 42);
  rslt_c = ex1_c(100, 200, 42);
  ASSERT_EQUAL(rslt_asm, rslt_c);

  rslt_asm = ex1_asm(123, 42, 1231231);
  rslt_c = ex1_c(123, 42, 1231231);
  ASSERT_EQUAL(rslt_asm, rslt_c);

  return OK;
}

// ==== Exercise 02 ============================================================

uint32_t ex2_c(uint32_t a, uint32_t b) {
  // Set bits 4-7 of a to b
  uint32_t result = a;
  result = result & ~0xF0;
  result = result | (b << 4);
  return result;
}

uint32_t ex2_asm(uint32_t a, uint32_t b) {
  // clang-format off
  uint32_t result;

  // HINT: Have a look at the available logic assembly instructions.
  //       There is one that is particularly useful :)
  //
  //       Make sure to not write to the output register until
  //       you have used all inputs!

  __asm volatile(
    // TODO Assembly:
    "BIC r4, %[inp_a], #0xF0 \n\t"
    "LSL r5, %[inp_b], #4 \n\t"
    "ORR %[rslt], r4, r5 \n\t"
    // Outputs:
    : [rslt] "=r" (result)
    // Inputs:
    : [inp_a] "r" (a), [inp_b] "r" (b)
    // Clobbers:
    : "r4", "r5", "r6"
  );

  return result;
  // clang-format on
}

int test_ex2(void) {
  uint32_t rslt_asm, rslt_c;

  rslt_asm = ex2_asm(0xFFFFFF, 0x0);
  rslt_c = ex2_c(0xFFFFFF, 0x0);
  ASSERT_EQUAL(rslt_asm, rslt_c);

  rslt_asm = ex2_asm(0xABCDEF, 0x7);
  rslt_c = ex2_c(0xABCDEF, 0x7);
  ASSERT_EQUAL(rslt_asm, rslt_c);

  rslt_asm = ex2_asm(0xABC0EF, 0x19);
  rslt_c = ex2_c(0xABC0EF, 0x19);
  ASSERT_EQUAL(rslt_asm, rslt_c);

  return OK;
}

// ==== Exercise 03 ============================================================

void ex3_c(uint32_t *a) {
  // XOR value stored at a with constant, write back to location a
  *a = *a ^ 0xABCD1234;
}

void ex3_asm(uint32_t *a) {
  // clang-format off

  // HINT: A pointer input contains the address of the value.
  //
  //       You will have to load the large constant into a scratch
  //       register in two steps.

  __asm volatile(
    // TODO Assembly:
    "LDR r4, [ %[inp_a] ] \n\t"
    "MOVW r5, #0x1234 \n\t"
    "MOVT r5, #0xABCD \n\t"
    "EOR r6, r4, r5 \n\t"
    "STR r6, [ %[inp_a] ] \n\t"
    // Outputs:
    :
    // Inputs:
    : [inp_a] "r" (a)
    // Clobbers:
    : "r4", "r5", "r6", "memory"
  );

  // clang-format on
}

int test_ex3(void) {
  uint32_t rslt_asm, rslt_c;

  rslt_asm = 0xFFFF;
  ex3_asm(&rslt_asm);
  rslt_c = 0xFFFF;
  ex3_c(&rslt_c);
  ASSERT_EQUAL(rslt_asm, rslt_c);

  rslt_asm = 0x1234;
  ex3_asm(&rslt_asm);
  rslt_c = 0x1234;
  ex3_c(&rslt_c);
  ASSERT_EQUAL(rslt_asm, rslt_c);

  rslt_asm = 0x0F0F;
  ex3_asm(&rslt_asm);
  rslt_c = 0x0F0F;
  ex3_c(&rslt_c);
  ASSERT_EQUAL(rslt_asm, rslt_c);

  return OK;
}

// ==== Exercise 04 ============================================================

uint32_t ex4_c(uint32_t a, uint32_t b, uint32_t c) {
  uint32_t result;

  if (c == 0) {
    result = a + b;
  } else {
    result = a - b;
  }

  return result;
}

// Optional - But feel free to try if you want :)
uint32_t ex4_asm(uint32_t a, uint32_t b, uint32_t c) {
  // clang-format off
  uint32_t result;

  // HINT: Remember that a branch, if not taken, continues to the next line.
  //       To jump to the end of your asm snippet, you can add a label after your
  //       last instruction.

  __asm volatile(
    // TODO Assembly:
    "CMP %[inp_c], #0 \n\t"
    "BEQ add_case \n\t"
    "SUB %[rslt], %[inp_a], %[inp_b] \n\t"
    "B end \n\t"
    "add_case: \n\t"
    "ADD %[rslt], %[inp_a], %[inp_b] \n\t"
    "end: \n\t"
    // Outputs:
    : [rslt] "=r" (result)
    // Inputs:
    : [inp_a] "r" (a), [inp_b] "r" (b), [inp_c] "r" (c)
    // Clobbers:
    : "r4", "r5", "r6"
  );

  return result;
  // clang-format on
}

int test_ex4(void) {
  uint32_t rslt_asm, rslt_c;

  rslt_asm = ex4_asm(10, 5, 0);
  rslt_c = ex4_c(10, 5, 0);
  ASSERT_EQUAL(rslt_asm, rslt_c);

  rslt_asm = ex4_asm(10, 5, 1);
  rslt_c = ex4_c(10, 5, 1);
  ASSERT_EQUAL(rslt_asm, rslt_c);

  rslt_asm = ex4_asm(10, 5, 100);
  rslt_c = ex4_c(10, 5, 100);
  ASSERT_EQUAL(rslt_asm, rslt_c);

  return OK;
}
