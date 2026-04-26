#include <stddef.h>

#include "../core/core.h"
#include "../s21_decimal.h"

// rounding down -5.7 -> -6 //  5.7 -> 5
int s21_floor(s21_decimal value, s21_decimal* result) {
  if (result == NULL) {
    return 1;
  }
  if (!is_valid_decimal(&value)) {
    return 1;
  }

  if (s21_truncate(value, result)) {
    return 1;
  }

  if (get_sign(&value) == 1 && !s21_is_equal(value, *result)) {
    s21_decimal one = {{1, 0, 0, 0}};
    s21_sub(*result, one, result);
  }

  return 0;
}