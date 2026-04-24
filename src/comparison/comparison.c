#include "../core/core.h"
#include "../s21_decimal.h"

// a < b
int s21_is_less(s21_decimal a, s21_decimal b) {
  if (is_zero(&a) && is_zero(&b)) {
    return 0;
  }

  int sign_a = get_sign(&a);
  int sign_b = get_sign(&b);
  if (sign_a != sign_b) {
    return sign_a > sign_b;
  }

  s21_decimal temp_a = a;
  s21_decimal temp_b = b;
  align_exp(&temp_a, &temp_b);
  int cmp = mantissa_cmp(&temp_a, &temp_b);
  if (sign_a == 0) {
    return (cmp < 0);
  } else {
    return (cmp > 0);
  }
}

// a == b
int s21_is_equal(s21_decimal a, s21_decimal b) {
  if (is_zero(&a) && is_zero(&b)) {
    return 1;
  }

  if (get_sign(&a) != get_sign(&b)) {
    return 0;
  }

  s21_decimal temp_a = a;
  s21_decimal temp_b = b;
  if (align_exp(&temp_a, &temp_b) != 0) {
    return 0;
  }

  return (mantissa_cmp(&temp_a, &temp_b) == 0);
}

// a <= b
int s21_is_less_or_equal(s21_decimal a, s21_decimal b) {
  return s21_is_less(a, b) || s21_is_equal(a, b);
}

// a > b
int s21_is_greater(s21_decimal a, s21_decimal b) {
  return !s21_is_less_or_equal(a, b);
}

// a >= b
int s21_is_greater_or_equal(s21_decimal a, s21_decimal b) {
  return !s21_is_less(a, b);
}

// a != b
int s21_is_not_equal(s21_decimal a, s21_decimal b) {
  return !s21_is_equal(a, b);
}
