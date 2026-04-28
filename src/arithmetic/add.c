#include <stddef.h>

#include "../core/core.h"
#include "../s21_decimal.h"

/**
 * @brief Convert, align and perform big-decimal add/sub.
 *
 * Scales operands to a common exponent and computes big_result with sign.
 * Handles equal-magnitude zero shortcut.
 *
 * @param value_1 First operand.
 * @param value_2 Second operand.
 * @param big_result Output big mantissa.
 * @param common In/out common exponent.
 * @param result_sign Output sign of result.
 * @param result Early result if operands cancel out.
 *
 * @return 0 on success, 3 if result already written (equal case).
 */
static int prepare_big_sum(s21_decimal value_1, s21_decimal value_2,
                           s21_big_decimal* big_result, int* common,
                           int* result_sign, s21_decimal* result) {
  int sign1 = get_sign(&value_1);
  int sign2 = get_sign(&value_2);

  int exp1 = get_exp(&value_1);
  int exp2 = get_exp(&value_2);
  *common = exp1 > exp2 ? exp1 : exp2;

  s21_big_decimal big1 = {0}, big2 = {0};
  decimal_to_big_decimal(&value_1, &big1);
  decimal_to_big_decimal(&value_2, &big2);

  if (*common - exp1 > 0) {
    big_decimal_mul10_n_times(&big1, &big1, *common - exp1);
  }
  if (*common - exp2 > 0) {
    big_decimal_mul10_n_times(&big2, &big2, *common - exp2);
  }

  if (sign1 == sign2) {
    *result_sign = sign1;
    big_decimal_add(&big1, &big2, big_result);
  } else {
    int cmp = big_decimal_cmp(&big1, &big2);
    if (cmp == 0) {
      *result = (s21_decimal){0};
      return 3;
    }
    if (cmp > 0) {
      *result_sign = sign1;
      big_decimal_sub(&big1, &big2, big_result);
    } else {
      *result_sign = sign2;
      big_decimal_sub(&big2, &big1, big_result);
    }
  }

  return 0;
}

/**
 * @brief Reduce big result to 96-bit decimal with rounding.
 *
 * Performs division by 10 until fit, applies banker's rounding,
 * handles overflow and writes final result.
 *
 * @param big_result Input/output big mantissa.
 * @param common In/out exponent.
 * @param result_sign Sign of result.
 * @param result Output decimal.
 *
 * @return 0 on success, 1 on +overflow, 2 on -overflow.
 */
static int finalize_big_sum(s21_big_decimal* big_result, int* common,
                            int result_sign, s21_decimal* result) {
  int last_rem = 0, sticky = 0;

  while (!big_decimal_has_no_overflow(big_result)) {
    int rem = big_decimal_div10(big_result);
    if (last_rem != 0) {
      sticky = 1;
    }
    last_rem = rem;
    if (--(*common) < 0) {
      return result_sign == S21_SIGN_NEG ? 2 : 1;
    }
  }

  if (last_rem == 5 && sticky) {
    last_rem = 6;
  }

  *result = (s21_decimal){0};
  big_decimal_to_decimal(big_result, result);

  int round_up =
      (last_rem > 5) || (last_rem == 5 && ((unsigned int)result->bits[0] & 1u));

  if (round_up) {
    s21_decimal one = {0};
    set_mantissa(&one, 1, 0, 0);
    int carry = mantissa_add(result, &one, result);
    if (carry) {
      if (*common == 0) {
        return result_sign == S21_SIGN_NEG ? 2 : 1;
      }
      int rem2 = mantissa_div10(result, result, 1);
      --(*common);
      bank_round(result, rem2);
    }
  }

  set_sign(result, result_sign);
  set_exp(result, *common);
  return 0;
}

/**
 * @brief Big-decimal fallback for addition.
 *
 * Used when standard exponent alignment overflows. Performs operation
 * in extended precision, then reduces to 96-bit with banker's rounding.
 *
 * @param value_1 First operand.
 * @param value_2 Second operand.
 * @param result Output result.
 *
 * @return 0 on success, 1 on +overflow, 2 on -overflow.
 */
static int add_via_big(s21_decimal value_1, s21_decimal value_2,
                       s21_decimal* result) {
  s21_big_decimal big_result = {0};
  int common = 0, result_sign = 0;

  int prep = prepare_big_sum(value_1, value_2, &big_result, &common,
                             &result_sign, result);
  if (prep == 3) {
    return 0;
  }

  return finalize_big_sum(&big_result, &common, result_sign, result);
}

int s21_add(s21_decimal value_1, s21_decimal value_2, s21_decimal* result) {
  if (result == NULL) {
    return 1;
  }
  if (!is_valid_decimal(&value_1) || !is_valid_decimal(&value_2)) {
    return 1;
  }

  if (is_zero(&value_1)) {
    *result = value_2;
    return 0;
  }
  if (is_zero(&value_2)) {
    *result = value_1;
    return 0;
  }

  int sign1 = get_sign(&value_1);
  int sign2 = get_sign(&value_2);

  s21_decimal copy_1 = value_1;
  s21_decimal copy_2 = value_2;

  if (align_exp(&copy_1, &copy_2) == 0) {
    int exp = get_exp(&copy_1);

    if (sign1 == sign2) {
      int overflow = mantissa_add(&copy_1, &copy_2, result);
      if (overflow) {
        int remain = mantissa_div10(result, result, 1);
        --exp;
        if (exp < 0) {
          return sign1 == S21_SIGN_NEG ? 2 : 1;
        }
        bank_round(result, remain);
      }
      set_sign(result, sign1);
    } else {
      int cmp = mantissa_cmp(&copy_1, &copy_2);
      if (cmp >= 0) {
        mantissa_sub(&copy_1, &copy_2, result);
        set_sign(result, sign1);
      } else {
        mantissa_sub(&copy_2, &copy_1, result);
        set_sign(result, sign2);
      }
    }

    set_exp(result, exp);
    return 0;
  }

  return add_via_big(value_1, value_2, result);
}
