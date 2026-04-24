#include "../core/core.h"
#include "../s21_decimal.h"
#include <limits.h>
#include <stddef.h>

int s21_from_int_to_decimal(int src, s21_decimal *dst) {
  if (dst == NULL) {
    return 1;
  }
  
  *dst = (s21_decimal){0};

  // sign
  int sign = src < 0 ? S21_SIGN_NEG : S21_SIGN_POS;
  set_sign(dst, sign);

  // mantissa
  unsigned int mantissa = 0;
  if (sign == S21_SIGN_NEG) {
    if (src == INT_MIN) {
      mantissa = (unsigned int)(-(src + 1)) + 1;
    } else {
      mantissa = (unsigned int)(-src);
    }
  } else {
    mantissa = (unsigned int)src;
  }
  set_mantisa(dst, mantissa, 0, 0);

  // exp
  set_exp(dst, 0);

  return 0;
}

int s21_from_float_to_decimal(float src, s21_decimal *dst) {
  
}

int s21_from_decimal_to_int(s21_decimal src, int *dst) {
  
}

int s21_from_decimal_to_float(s21_decimal src, float *dst) {
  
}
