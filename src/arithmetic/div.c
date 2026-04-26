#include <stddef.h>

#include "../core/core.h"
#include "../s21_decimal.h"
#include "helpers.h"

/**
 * @brief Gets the next decimal digit in division and updates remainder.
 *
 * Multiplies remainder by 10, divides by divisor, returns the digit,
 * and updates remainder.
 *
 * @param[in,out] remainder Current remainder; updated after division.
 * @param[in] divisor       Divisor.
 * @return Next digit (0–9), or -1 on error.
 */
static int next_digit(s21_decimal* remainder, s21_decimal* divisor) {
  if (mantissa_mul10(remainder, remainder)) {
    return -1;
  }
  s21_decimal digit = {0}, new_rem = {0};
  s21_big_decimal big = {0};
  decimal_to_big(remainder, &big);
  big_mantissa_div(&big, divisor, &digit, &new_rem);
  *remainder = new_rem;
  return (int)digit.bits[0];
}

int s21_div(s21_decimal value_1, s21_decimal value_2, s21_decimal* result) {
  if (result == NULL) {
    return 1;
  }
  if (!is_valid_decimal(&value_1) || !is_valid_decimal(&value_2)) {
    return 1;
  }

  if (is_zero(&value_2)) {
    return 3;
  }
  *result = (s21_decimal){0};
  if (is_zero(&value_1)) {
    return 0;
  }

  // sign & scale
  int result_sign = get_sign(&value_1) ^ get_sign(&value_2);
  int result_exp = get_exp(&value_1) - get_exp(&value_2);
  if (result_exp < 0) {
    if (mantissa_mul10_n_times(&value_1, &value_1, -result_exp)) {
      return overflow_code(result_sign);
    }
    result_exp = 0;
  }

  // integer division
  s21_decimal remainder = {0};
  s21_big_decimal big_value_1 = {0};
  decimal_to_big(&value_1, &big_value_1);
  if (big_mantissa_div(&big_value_1, &value_2, result, &remainder) == 2) {
    return overflow_code(result_sign);
  }

  // fractional digits
  int last_digit = 0;
  while (!is_zero(&remainder) && result_exp < S21_MAX_SCALE) {
    int digit = next_digit(&remainder, &value_2);
    s21_decimal d = {0}, next = {0};
    d.bits[0] = digit;
    if (digit < 0 || mantissa_mul10(result, &next) ||
        mantissa_add(&next, &d, &next)) {
      last_digit = digit < 0 ? 0 : digit;
      break;
    }
    *result = next;
    result_exp++;
  }

  // get rounding digit if stopped at scale limit
  if (last_digit == 0 && !is_zero(&remainder)) {
    int digit = next_digit(&remainder, &value_2);
    last_digit = digit < 0 ? 0 : digit;
  }

  // bank round
  int err =
      bank_round_with_scale_guard(result, &result_exp, last_digit, result_sign);
  if (err) {
    return err;
  }

  set_sign(result, result_sign);
  set_exp(result, result_exp);
  return 0;
}
