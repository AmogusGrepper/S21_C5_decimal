#include <stddef.h>
#include <stdint.h>

#include "../core/core.h"
#include "../s21_decimal.h"
#include "helpers.h"

// ========================
// ==== STATIC HELPERS ====
// ========================

/**
 * @brief Extract next decimal digit from remainder / divisor.
 *
 * Multiplies remainder by 10, divides by divisor, and returns the
 * integer digit [0–9]. Updates remainder in-place.
 *
 * @param[in,out] remainder Current remainder (scaled and reduced)
 * @param[in] divisor       Divisor for digit extraction
 *
 * @return Digit [0–9], or -1 on overflow (mul10 failure)
 */
static int next_digit(s21_decimal* remainder, s21_decimal* divisor) {
  s21_big_decimal big = {0};
  decimal_to_big_decimal(remainder, &big);
  if (big_decimal_mul10(&big, &big)) {
    return -1;
  }
  s21_decimal digit = {0}, new_rem = {0};
  big_decimal_div(&big, divisor, &digit, &new_rem);
  *remainder = new_rem;
  remainder->bits[3] = 0;
  return (int)digit.bits[0];
}

/**
 * @brief Remove trailing zeros from mantissa by reducing scale.
 *
 * Divides result by 10 while divisible and scale > 0, updating both
 * mantissa and exponent accordingly.
 *
 * @param[in,out] result     Decimal value (mantissa updated)
 * @param[in,out] result_exp Scale (decreased with removed zeros)
 */
static void remove_trailing_zeros(s21_decimal* result, int* result_exp) {
  s21_decimal copy = (s21_decimal)*result;
  set_exp(&copy, *result_exp);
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
  *result_exp -= counter;
}

/**
 * @brief Extracts fractional digits into result and returns rounding digit.
 *
 * Iteratively appends base-10 digits from remainder / value_2 to result
 * until remainder == 0, scale limit reached, or mantissa overflow.
 *
 * @param[out] result      Accumulated decimal (mantissa updated in-place)
 * @param[in,out] remainder Current remainder (updated during extraction)
 * @param[in] value_2      Divisor used to compute next digit
 * @param[in,out] result_exp Current scale (incremented per digit)
 *
 * @return Last extracted digit (adjusted for rounding, incl. sticky bit)
 */
static int accumulate_fractional_digits(s21_decimal* result,
                                        s21_decimal* remainder,
                                        s21_decimal* value_2, int* result_exp) {
  // collect digits
  int last_digit = 0;
  int has_rounding_digit = 0;
  while (!is_zero(remainder) && *result_exp < S21_MAX_SCALE) {
    int digit = next_digit(remainder, value_2);
    s21_decimal d = {0}, next_r = {0};
    d.bits[0] = (digit < 0) ? 0 : digit;

    // result = result * 10 + digit
    if (digit < 0 || mantissa_mul10(result, &next_r) ||
        mantissa_add(&next_r, &d, &next_r)) {
      // overflow -> the attempted digit IS the rounding digit
      last_digit = (digit < 0) ? 0 : digit;
      has_rounding_digit = 1;
      break;
    }

    *result = next_r;
    (*result_exp)++;
  }

  // get extra digit for rounding only when the loop ended normally
  if (!has_rounding_digit && !is_zero(remainder)) {
    int digit = next_digit(remainder, value_2);
    last_digit = (digit < 0) ? 0 : digit;
  }

  // sticky bit: > 0.5 -> round up
  if (last_digit == 5 && !is_zero(remainder)) {
    last_digit = 6;
  }

  return last_digit;
}

// ====================
// ==== PUBLIC API ====
// ====================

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
  int result_exp = get_exp(&value_1) - get_exp(&value_2);

  // integer division via big_decimal
  s21_decimal remainder = {0};
  s21_big_decimal big_value_1 = {0};
  decimal_to_big_decimal(&value_1, &big_value_1);

  // pre-scale value_1 if result_exp < 0 to prevent overflow
  if (result_exp < 0) {
    big_decimal_mul10_n_times(&big_value_1, &big_value_1, -result_exp);
    result_exp = 0;
  }

  // integer division with big_decimal
  if (big_decimal_div(&big_value_1, &value_2, result, &remainder) == 2) {
    return overflow_code(result_sign);
  }
  remainder.bits[3] = 0;

  int last_digit =
      accumulate_fractional_digits(result, &remainder, &value_2, &result_exp);

  int err =
      bank_round_with_scale_guard(result, &result_exp, last_digit, result_sign);
  if (err) {
    return err;
  }

  remove_trailing_zeros(result, &result_exp);

  set_sign(result, result_sign);
  set_exp(result, result_exp);
  if (is_zero(result)) {
    return 2;
  }
  return 0;
}
