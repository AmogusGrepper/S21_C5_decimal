#include <stddef.h>

#include "../core/core.h"
#include "../s21_decimal.h"
#include "helpers.h"

int s21_mul(s21_decimal value_1, s21_decimal value_2, s21_decimal* result) {
  if (result == NULL) {
    return 1;
  }
  if (!is_valid_decimal(&value_1) || !is_valid_decimal(&value_2)) {
    return 1;
  }

  *result = (s21_decimal){0};

  // zero check
  if (is_zero(&value_1) || is_zero(&value_2)) {
    return 0;
  }

  // sign
  int sign1 = get_sign(&value_1);
  int sign2 = get_sign(&value_2);
  int result_sign = sign1 ^ sign2;

  // scale
  int exp1 = get_exp(&value_1);
  int exp2 = get_exp(&value_2);
  int result_exp = exp1 + exp2;

  s21_big_decimal big_result = {0};
  big_decimal_mul(&value_1, &value_2, &big_result);

  int remainder = 0;
  int sticky = 0;
  while (result_exp > S21_MAX_SCALE ||
         !big_decimal_has_no_overflow(&big_result)) {
    if (remainder != 0) {
      sticky = 1;
    }
    remainder = big_decimal_div10(&big_result);
    --result_exp;
    if (result_exp < 0) {
      return result_sign ? 2 : 1;
    }
  }
  if (remainder == 5 && sticky) {
    remainder = 6;
  }

  // convert
  if (big_decimal_to_decimal(&big_result, result)) {
    return overflow_code(result_sign);
  }

  // bank round
  int err =
      bank_round_with_scale_guard(result, &result_exp, remainder, result_sign);
  if (err) {
    return err;
  }
  set_sign(result, result_sign);
  set_exp(result, result_exp);
  if (is_zero(result)) {
    return 2;
  }
  return 0;
}
