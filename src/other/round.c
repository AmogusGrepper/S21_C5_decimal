#include "../core/core.h"
#include "../s21_decimal.h"

// round 2.5 -> 2 // 3.5 -> 4
int s21_round(s21_decimal value, s21_decimal *result) {
  *result = value;
  int scale = get_exp(&value);
  int last_remainder = 0;

  for (int i = 0; i < scale; i++) {
    last_remainder = mantissa_div10(result, result);
  }
  bank_round(result, last_remainder);
  set_exp(result, 0);

  return 0;
}