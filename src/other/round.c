#include <stddef.h>

#include "../core/core.h"
#include "../s21_decimal.h"

// round 2.5 -> 2 // 3.5 -> 4
int s21_round(s21_decimal value, s21_decimal* result) {
  if (result == NULL || !is_valid_decimal(&value)) {
    return 1;
  }

  *result = value;
  int exp = get_exp(&value);
  int last_remainder = 0;
  int sticky = 0;

  for (int i = 0; i < exp; i++) {
    int rem = mantissa_div10(result, result, 0);
    if (i < exp - 1) {
      if (rem != 0) {
        sticky = 1;
      }
    } else {
      last_remainder = rem;
    }
  }

  if (last_remainder == 5 && sticky) {
    last_remainder = 6;
  }

  bank_round(result, last_remainder);
  set_exp(result, 0);
  return 0;
}