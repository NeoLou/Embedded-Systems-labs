#ifndef TASKS_H_
#define TASKS_H_

#define ERR 1
#define OK  0

#define ASSERT_EQUAL(_a_, _b_)                                                                                         \
  do {                                                                                                                 \
    if ((_a_) != (_b_)) {                                                                                              \
      return ERR;                                                                                                      \
    }                                                                                                                  \
  } while (0)

int test_ex1(void);
int test_ex2(void);
int test_ex3(void);
int test_ex4(void);

#endif /* TASKS_H_ */
