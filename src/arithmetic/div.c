#include <stddef.h>
#include <stdint.h>

#include "../core/core.h"
#include "../s21_decimal.h"
#include "helpers.h"

// extracts next fractional digit: remainder *= 10, returns digit (0-9) or -1 on overflow
static int next_digit(s21_decimal* remainder, s21_decimal* divisor) {
  if (mantissa_mul10(remainder, remainder)) {
    return -1;
  }
  s21_decimal digit = {0}, new_rem = {0};
  s21_big_decimal big = {0};
  decimal_to_big_decimal(remainder, &big);
  big_decimal_div(&big, divisor, &digit, &new_rem);
  *remainder = new_rem;
  remainder->bits[3] = 0;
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

  int result_sign = get_sign(&value_1) ^ get_sign(&value_2);

  // result_exp = scale(value_1) - scale(value_2)
  // because (A/10^s1) / (B/10^s2) = (A/B) * 10^(s2-s1)
  int result_exp = get_exp(&value_1) - get_exp(&value_2);

  // ---- integer division via big_decimal ----
  s21_decimal remainder = {0};
  s21_big_decimal big_value_1 = {0};
  decimal_to_big_decimal(&value_1, &big_value_1);

  // if result_exp < 0, pre-scale value_1 by 10^(-result_exp) in big_decimal
  // to avoid 96-bit overflow (e.g. MAX * 10); example: MAX(scale=0) / X(scale=1)
  if (result_exp < 0) {
    for (int i = 0; i < -result_exp; i++) {
      big_decimal_mul10(&big_value_1, &big_value_1);
    }
    result_exp = 0;
  }

  // integer division big_value_1 / value_2
  if (big_decimal_div(&big_value_1, &value_2, result, &remainder) == 2) {
    return overflow_code(result_sign);
  }
  remainder.bits[3] = 0;

  // ---- accumulate fractional digits ----
  // collect digits while remainder is non-zero and scale limit not reached
  int last_digit = 0;
  while (!is_zero(&remainder) && result_exp < S21_MAX_SCALE) {
    int digit = next_digit(&remainder, &value_2);
    s21_decimal d = {0}, next_r = {0};
    d.bits[0] = (digit < 0) ? 0 : digit;

    // try to extend result: result = result * 10 + digit
    if (digit < 0 || mantissa_mul10(result, &next_r) ||
        mantissa_add(&next_r, &d, &next_r)) {
      // mantissa full — save this digit for rounding
      last_digit = (digit < 0) ? 0 : digit;
      break;
    }

    *result = next_r;
    result_exp++;
  }

  // exited by scale limit (not overflow) — fetch one more digit for rounding
  if (last_digit == 0 && !is_zero(&remainder)) {
    int digit = next_digit(&remainder, &value_2);
    last_digit = (digit < 0) ? 0 : digit;
  }

  // sticky bit: if remainder non-zero after extracting last_digit, the fraction
  // was strictly > last_digit/10; when last_digit==5 that means > 0.5, always round up
  if (last_digit == 5 && !is_zero(&remainder)) {
    last_digit = 6;
  }

  // ---- bank round with overflow guard ----
  int err =
      bank_round_with_scale_guard(result, &result_exp, last_digit, result_sign);
  if (err) {
    return err;
  }

  // remove trailing zeros
  s21_decimal copy = (s21_decimal)*result;
  set_exp(&copy, result_exp);
  int counter = 0;
  while (get_exp(&copy) > 0) {
    int rem = mantissa_div10(&copy, &copy, 0);
    if (rem != 0) {
      break;
    }
    set_exp(&copy, get_exp(&copy) - 1);
    counter++;
  }

  if (counter > 0) {
    mantissa_div10_n_times(result, result, counter);
  }
  result_exp -= counter;

  set_sign(result, result_sign);
  set_exp(result, result_exp);
  return 0;
}
