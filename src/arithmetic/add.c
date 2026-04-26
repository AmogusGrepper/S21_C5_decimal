#include <stddef.h>

#include "../core/core.h"
#include "../s21_decimal.h"

int s21_add(s21_decimal value_1, s21_decimal value_2, s21_decimal* result) {
  if (result == NULL) {
    return 1;
  }
  if (!is_valid_decimal(&value_1) || !is_valid_decimal(&value_2)) {
    return 1;
  }

  // zero check
  if (is_zero(&value_1)) {
    *result = value_2;
    return 0;
  }
  if (is_zero(&value_2)) {
    *result = value_1;
    return 0;
  }

  // align
  s21_decimal copy_1 = value_1;
  s21_decimal copy_2 = value_2;

  if (align_exp(&copy_1, &copy_2)) {
    s21_decimal* bigger =
        get_exp(&value_1) > get_exp(&value_2) ? &value_1 : &value_2;
    s21_decimal* smaller =
        get_exp(&value_1) > get_exp(&value_2) ? &value_2 : &value_1;

    while (get_exp(bigger) != get_exp(smaller)) {
      int remainder = mantissa_div10(bigger, bigger, 0);
      set_exp(bigger, get_exp(bigger) - 1);
      bank_round(bigger, remainder);
    }
  } else {
    value_1 = copy_1;
    value_2 = copy_2;
  }

  // calculate
  int sign1 = get_sign(&value_1);
  int sign2 = get_sign(&value_2);
  int exp = get_exp(&value_1);

  if (sign1 == sign2) {
    int overflow = mantissa_add(&value_1, &value_2, result);
    if (overflow) {
      int remain = mantissa_div10(result, result, 1);
      --exp;
      if (exp < 0) {
        return sign1 == S21_SIGN_NEG ? 2 : 1;
      }
      bank_round(result, remain);
    }
    set_sign(result, sign1);
  } else {
    int cmp = mantissa_cmp(&value_1, &value_2);
    if (cmp >= 0) {
      mantissa_sub(&value_1, &value_2, result);
      set_sign(result, sign1);
    } else {
      mantissa_sub(&value_2, &value_1, result);
      set_sign(result, sign2);
    }
  }

  set_exp(result, exp);

  return 0;
}
