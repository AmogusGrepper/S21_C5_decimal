#include <stddef.h>

#include "../core/core.h"
#include "../s21_decimal.h"

int s21_add(s21_decimal value_1, s21_decimal value_2, s21_decimal* result) {
  if (result == NULL) {
    return 1;
  }
  if (!is_valid_decimal(&value_1) || !is_valid_decimal(&value_2)) {
    return 1;
  }

  // zero check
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

  // align using s21_decimal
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

  // ---- Fallback: align_exp failed (one operand near MAX) ----
  // use big_decimal to avoid overflow during scale alignment

  int exp1 = get_exp(&value_1);
  int exp2 = get_exp(&value_2);
  int common = exp1 > exp2 ? exp1 : exp2;

  // convert to big_decimal and scale both to common exponent
  s21_big_decimal big1 = (s21_big_decimal){0}, big2 = (s21_big_decimal){0};
  decimal_to_big_decimal(&value_1, &big1);
  decimal_to_big_decimal(&value_2, &big2);
  if (common - exp1 > 0) {
    big_decimal_mul10_n_times(&big1, &big1, common - exp1);
  }
  if (common - exp2 > 0) {
    big_decimal_mul10_n_times(&big2, &big2, common - exp2);
  }

  // add or subtract magnitudes according to signs
  s21_big_decimal big_result = (s21_big_decimal){0};
  int result_sign = 0;

  if (sign1 == sign2) {
    result_sign = sign1;
    big_decimal_add(&big1, &big2, &big_result);
  } else {
    int cmp = big_decimal_cmp(&big1, &big2);
    if (cmp == 0) {
      *result = (s21_decimal){0};
      return 0;
    }
    if (cmp > 0) {
      result_sign = sign1;
      big_decimal_sub(&big1, &big2, &big_result);
    } else {
      result_sign = sign2;
      big_decimal_sub(&big2, &big1, &big_result);
    }
  }

  // reduce big result to 96 bits dividing by 10; track last_rem and sticky
  // (whether any non-zero digit preceded it) for correct banker's round
  int last_rem = 0, sticky = 0;
  while (!big_decimal_has_no_overflow(&big_result)) {
    int rem = big_decimal_div10(&big_result);
    // previous last_rem moves deeper — set sticky if it was non-zero
    if (last_rem != 0) {
      sticky = 1;
    }
    last_rem = rem;
    if (--common < 0) {
      return result_sign == S21_SIGN_NEG ? 2 : 1;
    }
  }

  // fractional part exactly 0.5 but followed by non-zero digits → strictly > 0.5, always round up
  if (last_rem == 5 && sticky) {
    last_rem = 6;
  }

  // store mantissa result
  *result = (s21_decimal){0};
  big_decimal_to_decimal(&big_result, result);

  // apply banker's rounding; last decimal digit parity equals bits[0] parity
  int round_up =
      (last_rem > 5) || (last_rem == 5 && ((unsigned int)result->bits[0] & 1u));

  if (round_up) {
    s21_decimal one = (s21_decimal){0};
    set_mantissa(&one, 1, 0, 0);
    int carry = mantissa_add(result, &one, result);
    if (carry) {
      // mantissa overflowed after rounding (result became {0,0,0})
      if (common == 0) {
        return result_sign == S21_SIGN_NEG ? 2 : 1;
      }
      // divide by 10, accounting for carry=1
      int rem2 = mantissa_div10(result, result, 1);
      --common;
      bank_round(result, rem2);
    }
  }

  set_sign(result, result_sign);
  set_exp(result, common);
  return 0;
}
