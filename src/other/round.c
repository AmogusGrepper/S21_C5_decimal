#include <stddef.h>

#include "../core/core.h"
#include "../s21_decimal.h"

// round 2.5 -> 3 // 3.5 -> 4
int s21_round(s21_decimal value, s21_decimal* result) {
  if (result == NULL || !is_valid_decimal(&value)) {
    return 1;
  }

  *result = value;
  int exp = get_exp(&value);
  int last_remainder = 0;

  for (int i = 0; i < exp; i++) {
    int rem = mantissa_div10(result, result, 0);
    last_remainder = rem;
  }
  set_exp(result, 0);

  if (last_remainder >= 5) {
    s21_decimal one = (s21_decimal){0};
    set_mantissa(&one, 1, 0, 0);
    set_sign(&one, get_sign(result));
    s21_add(*result, one, result);
  }

  return 0;
}