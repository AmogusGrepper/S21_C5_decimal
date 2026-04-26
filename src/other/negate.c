#include <stddef.h>

#include "../core/core.h"
#include "../s21_decimal.h"

// reverse sign -1 -> 1
int s21_negate(s21_decimal value, s21_decimal* result) {
  if (result == NULL) {
    return 1;
  }
  if (!is_valid_decimal(&value)) {
    return 1;
  }

  *result = value;
  set_sign(result, !get_sign(&value));
  return 0;
}