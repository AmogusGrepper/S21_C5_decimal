#include "../core/core.h"
#include "../s21_decimal.h"

static int will_round_up(s21_decimal *value, int remainder) {
  if (remainder > 5) {
    return 1;
  }
  if (remainder < 5) {
    return 0;
  }
  return (unsigned int)value->bits[0] & 1u;
}

static int is_mantissa_max(s21_decimal *value) {
  return (unsigned int)value->bits[0] == 0xFFFFFFFF &&
         (unsigned int)value->bits[1] == 0xFFFFFFFF &&
         (unsigned int)value->bits[2] == 0xFFFFFFFF;
}

int s21_mul(s21_decimal value_1, s21_decimal value_2, s21_decimal *result) {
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
  int scale1 = get_exp(&value_1);
  int scale2 = get_exp(&value_2);
  int result_scale = scale1 + scale2;

  s21_big_decimal big_result = {0};
  big_mantissa_mul(&value_1, &value_2, &big_result);

  int remainder = 0;
  while (result_scale > 28 || !has_no_overflow(&big_result)) {
    remainder = big_mantissa_div10(&big_result);
    --result_scale;
    if (result_scale < 0) {
      return result_sign ? 2 : 1;
    }
  }

  // convert
  if (big_to_decimal(&big_result, result)) {
    return result_sign ? 2 : 1;
  }

  // bank round
  if (will_round_up(result, remainder) && is_mantissa_max(result)) {
    if (result_scale == 0) {
      return result_sign ? 2 : 1;
    }
    mantissa_div10(result, result);
    --result_scale;
  }

  bank_round(result, remainder);
  set_sign(result, result_sign);
  set_exp(result, result_scale);

  return 0;
}
