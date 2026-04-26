#include "../core/core.h"
#include "../s21_decimal.h"

// a < b
int s21_is_less(s21_decimal a, s21_decimal b) {
  if (!is_valid_decimal(&a) || !is_valid_decimal(&b)) {
    return 0;
  }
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

  if (align_exp(&temp_a, &temp_b) != 0) {
    int scale_a = get_exp(&a), scale_b = get_exp(&b);
    int a_is_bigger = (scale_a <= scale_b);
    if (sign_a == 0) {
      return a_is_bigger ? 0 : 1;
    } else {
      return a_is_bigger ? 1 : 0;
    }
  }

  int cmp = mantissa_cmp(&temp_a, &temp_b);
  return (sign_a == 0) ? (cmp < 0) : (cmp > 0);
}

// a == b
int s21_is_equal(s21_decimal a, s21_decimal b) {
  if (!is_valid_decimal(&a) || !is_valid_decimal(&b)) {
    return 0;
  }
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
