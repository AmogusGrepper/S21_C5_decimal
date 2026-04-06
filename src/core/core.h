#ifndef S21_DECIMAL_CORE_H_
#define S21_DECIMAL_CORE_H_

#include "../s21_decimal.h"

#include <limits.h>

#define S21_MAX_SCALE 28
#define S21_SIGN_POS 0
#define S21_SIGN_NEG 1

#define BITS_IN_WORD (sizeof(int) * CHAR_BIT)

typedef struct {
  unsigned int bits[8];
} s21_big_decimal;

typedef union {
  float f;
  unsigned int bits;
} s21_float_bits;

// sign
extern int get_sign(s21_decimal *value);
extern void set_sign(s21_decimal *value, int sign);

// exponent
extern int get_exp(s21_decimal *value);
extern void set_exp(s21_decimal *value, int scale);

// state
extern int is_zero(s21_decimal *value);

// mantissa compare and arithmetics
extern int mantissa_cmp(s21_decimal *a, s21_decimal *b);
extern int mantissa_add(s21_decimal *a, s21_decimal *b, s21_decimal *result);
extern int mantissa_sub(s21_decimal *a, s21_decimal *b, s21_decimal *result);
extern int mantissa_mul10(s21_decimal *value, s21_decimal *result);
extern int mantissa_mul10_n_times(s21_decimal *value, s21_decimal *result,
                                  int n);
extern int mantissa_div10(s21_decimal *value, s21_decimal *result);

// big mantissa ops
extern void big_mantissa_mul(s21_decimal *a, s21_decimal *b,
                             s21_big_decimal *result);
extern int big_mantissa_div(s21_big_decimal *a, s21_decimal *b,
                            s21_decimal *result, s21_decimal *remainder);
extern int big_mantissa_div10(s21_big_decimal *value);
extern int big_to_decimal(s21_big_decimal *src, s21_decimal *dst);

// compare and round
extern int scale_align(s21_decimal *a, s21_decimal *b);
extern void bank_round(s21_decimal *value, int remainder);

#endif
