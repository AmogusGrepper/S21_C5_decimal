#include <stddef.h>

#include "../core/core.h"
#include "../s21_decimal.h"

// drop fractional 1.2 -> 1 // 3.5 -> 3
int s21_truncate(s21_decimal value, s21_decimal* result) {
  if (result == NULL) {
    return 1;
  }
  if (!is_valid_decimal(&value)) {
    return 1;
  }

  *result = value;
  int exp = get_exp(&value);
  for (int i = 0; i < exp; i++) {
    mantissa_div10(result, result, 0);
  }
  set_exp(result, 0);

  return 0;
}