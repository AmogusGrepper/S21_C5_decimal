#include "../core/core.h"
#include "../s21_decimal.h"
#include <stddef.h>

// drop fractional 1.2 -> 1 // 3.5 -> 3
int s21_truncate(s21_decimal value, s21_decimal *result) {
  if (result == NULL) {
    return 1;
  }

  *result = value;
  int exp = get_exp(&value);
  for (int i = 0; i < exp; i++) {
    mantissa_div10(result, result);
  }
  set_exp(result, 0);

  return 0;
}