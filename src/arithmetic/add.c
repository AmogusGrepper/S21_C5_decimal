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
    int exp = get_exp(&value_1);

    if (sign1 == sign2) {
      int overflow = mantissa_add(&value_1, &value_2, result);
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
      int cmp = mantissa_cmp(&value_1, &value_2);
      if (cmp >= 0) {
        mantissa_sub(&value_1, &value_2, result);
        set_sign(result, sign1);
      } else {
        mantissa_sub(&value_2, &value_1, result);
        set_sign(result, sign2);
      }
    }

    set_exp(result, exp);
  }

  // ---- Fallback: align_exp не удался (один из операндов близок к MAX) ----
  // Используем big_decimal чтобы избежать переполнения при масштабировании

  int exp1 = get_exp(&value_1);
  int exp2 = get_exp(&value_2);
  int common = exp1 > exp2 ? exp1 : exp2;

  // Переводим в big_decimal и масштабируем оба до общего масштаба
  s21_big_decimal big1 = (s21_big_decimal){0}, big2 = (s21_big_decimal){0};
  decimal_to_big(&value_1, &big1);
  decimal_to_big(&value_2, &big2);
  if (common - exp1 > 0) {
    big_decimal_mul10_n_times(&big1, &big1, common - exp1);
  }
  if (common - exp2 > 0) {
    big_decimal_mul10_n_times(&big2, &big2, common - exp2);
  }

  // Складываем или вычитаем модули с учётом знаков
  s21_big_decimal big_result = (s21_big_decimal){0};
  int result_sign = 0;

  if (sign1 == sign2) {
    result_sign = sign1;
    big_add(&big1, &big2, &big_result);
  } else {
    int cmp = big_decimal_cmp(&big1, &big2);
    if (cmp == 0) {
      *result = (s21_decimal){0};
      return 0;
    }
    if (cmp > 0) {
      result_sign = sign1;
      big_sub(&big1, &big2, &big_result);
    } else {
      result_sign = sign2;
      big_sub(&big2, &big1, &big_result);
    }
  }

  // Нормализуем big_res до 96 бит, деля на 10 пока нужно.
  // Отслеживаем last_rem (последний остаток) и sticky
  // (были ли ненулевые цифры ДО него) для корректного banker's round.
  int last_rem = 0, sticky = 0;
  while (!big_decimal_has_no_overflow(&big_result)) {
    int rem = big_mantissa_div10(&big_result);
    // Предыдущий last_rem уходит "вглубь" — если он ненулевой, ставим sticky
    if (last_rem != 0) {
      sticky = 1;
    }
    last_rem = rem;
    if (--common < 0) {
      return result_sign == S21_SIGN_NEG ? 2 : 1;
    }
  }

  // Если дробная часть ровно 0.5, но ПОСЛЕ неё были ненулевые цифры —
  // это строго > 0.5, значит всегда округляем вверх (не banker's)
  if (last_rem == 5 && sticky) {
    last_rem = 6;
  }

  // Записываем мантиссу результата
  *result = (s21_decimal){0};
  big_to_decimal(&big_result, result);

  // Применяем banker's rounding.
  // Чётность последней десятичной цифры == чётность bits[0] (доказано).
  int round_up =
      (last_rem > 5) || (last_rem == 5 && ((unsigned int)result->bits[0] & 1u));

  if (round_up) {
    s21_decimal one = (s21_decimal){0};
    set_mantisa(&one, 1, 0, 0);
    int carry = mantissa_add(result, &one, result);
    if (carry) {
      // Мантисса переполнилась после округления (result стал {0,0,0})
      if (common == 0) {
        return result_sign == S21_SIGN_NEG ? 2 : 1;
      }
      // Делим на 10 с учётом переноса carry=1
      int rem2 = mantissa_div10(result, result, 1);
      --common;
      bank_round(result, rem2);
    }
  }

  set_sign(result, result_sign);
  set_exp(result, common);
  return 0;

  return 0;
}
