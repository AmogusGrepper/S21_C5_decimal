#include <stddef.h>

#include "../core/core.h"
#include "../s21_decimal.h"

int s21_sub(s21_decimal value_1, s21_decimal value_2, s21_decimal* result) {
  if (result == NULL) {
    return 1;
  }
  if (!is_valid_decimal(&value_1) || !is_valid_decimal(&value_2)) {
    return 1;
  }
  if (s21_negate(value_2, &value_2)) {
    return 1;
  }
  return s21_add(value_1, value_2, result);
}
