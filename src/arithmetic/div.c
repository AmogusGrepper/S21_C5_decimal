// #include <stddef.h>

// #include "../core/core.h"
// #include "../s21_decimal.h"
// #include "helpers.h"

// /**
//  * @brief Gets the next decimal digit in division and updates remainder.
//  *
//  * Multiplies remainder by 10, divides by divisor, returns the digit,
//  * and updates remainder.
//  *
//  * @param[in,out] remainder Current remainder; updated after division.
//  * @param[in] divisor       Divisor.
//  * @return Next digit (0–9), or -1 on error.
//  */
// static int next_digit(s21_decimal* remainder, s21_decimal* divisor) {
//   if (mantissa_mul10(remainder, remainder)) {
//     return -1;
//   }
//   s21_decimal digit = {0}, new_rem = {0};
//   s21_big_decimal big = {0};
//   decimal_to_big(remainder, &big);
//   big_mantissa_div(&big, divisor, &digit, &new_rem);
//   *remainder = new_rem;
//   return (int)digit.bits[0];
// }

// int s21_div(s21_decimal value_1, s21_decimal value_2, s21_decimal* result) {
//   if (result == NULL) {
//     return 1;
//   }
//   if (!is_valid_decimal(&value_1) || !is_valid_decimal(&value_2)) {
//     return 1;
//   }

//   if (is_zero(&value_2)) {
//     return 3;
//   }
//   *result = (s21_decimal){0};
//   if (is_zero(&value_1)) {
//     return 0;
//   }

//   // sign & scale
//   int result_sign = get_sign(&value_1) ^ get_sign(&value_2);
//   int result_exp = get_exp(&value_1) - get_exp(&value_2);

//   // integer division
//   s21_decimal remainder = {0};
//   s21_big_decimal big_value_1 = {0};
//   decimal_to_big(&value_1, &big_value_1);
//   if (result_exp < 0) {
//     big_decimal_mul10_n_times(&big_value_1, &big_value_1, -result_exp);
//   }
//   result_exp = 0;

//   if (big_mantissa_div(&big_value_1, &value_2, result, &remainder) == 2) {
//     return overflow_code(result_sign);
//   }

//   // value_1    = 7.9228162514264337593543950335
//   // value_2    = 10
//   // result_act = 7922816251426433759354395033.5
//   // result_exp = 0.7922816251426433759354395034

//   // fractional digits
//   int last_digit = 0;
//   while (!is_zero(&remainder) && result_exp < S21_MAX_SCALE) {
//     int digit = next_digit(&remainder, &value_2);
//     s21_decimal d = {0}, next = {0};
//     d.bits[0] = digit;

//     if (digit < 0 || mantissa_mul10(result, &next) ||
//         mantissa_add(&next, &d, &next)) {
//       last_digit = (digit < 0) ? 0 : digit;
//       break;
//     }

//     *result = next;
//     result_exp++;
//   }

//   // get rounding digit if stopped at scale limit
//   if (last_digit == 0 && !is_zero(&remainder)) {
//     int digit = next_digit(&remainder, &value_2);
//     last_digit = digit < 0 ? 0 : digit;
//   }

//   if (last_digit == 5 && !is_zero(&remainder)) {
//     last_digit = 6;
//   }

//   // bank round
//   int err =
//       bank_round_with_scale_guard(result, &result_exp, last_digit, result_sign);
//   if (err) {
//     return err;
//   }

//   set_sign(result, result_sign);
//   set_exp(result, result_exp);
//   return 0;
// }

#include <stddef.h>
#include <stdint.h>

#include "../core/core.h"
#include "../s21_decimal.h"
#include "helpers.h"

// Умножает big_decimal на 10 на месте
static void big_mul10(s21_big_decimal* v) {
  uint64_t carry = 0;
  for (int i = 0; i < 8; i++) {
    uint64_t cur = (uint64_t)v->bits[i] * 10 + carry;
    v->bits[i] = (unsigned int)(cur & 0xFFFFFFFFu);
    carry = cur >> 32;
  }
}

/**
 * @brief Вычисляет следующую дробную цифру частного.
 *
 * Умножает remainder на 10, делит на divisor, возвращает цифру (0-9)
 * и обновляет remainder. Возвращает -1 при переполнении mul10.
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

  int result_sign = get_sign(&value_1) ^ get_sign(&value_2);

  // Изначальный масштаб результата = scale(value_1) - scale(value_2)
  // Отражает тот факт: (A / 10^s1) / (B / 10^s2) = (A/B) * 10^(s2-s1)
  int result_exp = get_exp(&value_1) - get_exp(&value_2);

  // ---- Целочисленное деление через big_decimal ----
  s21_decimal remainder = {0};
  s21_big_decimal big_value_1 = {0};
  decimal_to_big(&value_1, &big_value_1);

  // Если result_exp < 0, нам нужно домножить value_1 на 10^(-result_exp),
  // чтобы компенсировать разницу масштабов. Делаем это в big_decimal,
  // чтобы избежать переполнения 96-битной мантиссы (например MAX * 10).
  // Пример: MAX(scale=0) / X(scale=1) → result_exp=-1 → умножаем big на 10.
  if (result_exp < 0) {
    for (int i = 0; i < -result_exp; i++) {
      big_mul10(&big_value_1);
    }
    result_exp = 0;
  }

  // Целочисленное деление big_value_1 / value_2
  if (big_mantissa_div(&big_value_1, &value_2, result, &remainder) == 2) {
    return overflow_code(result_sign);
  }

  // ---- Накопление дробных цифр ----
  // Добираем дробные цифры пока есть остаток и не достигли лимита масштаба
  int last_digit = 0;
  while (!is_zero(&remainder) && result_exp < S21_MAX_SCALE) {
    int digit = next_digit(&remainder, &value_2);
    s21_decimal d = {0}, next_r = {0};
    d.bits[0] = (digit < 0) ? 0 : digit;

    // Пробуем добавить новую цифру: result = result * 10 + digit
    if (digit < 0 || mantissa_mul10(result, &next_r) ||
        mantissa_add(&next_r, &d, &next_r)) {
      // Мантисса переполнилась — сохраняем эту цифру для округления
      last_digit = (digit < 0) ? 0 : digit;
      break;
    }

    *result = next_r;
    result_exp++;
  }

  // Если вышли по лимиту масштаба, а не по переполнению мантиссы —
  // берём ещё одну цифру для округления
  if (last_digit == 0 && !is_zero(&remainder)) {
    int digit = next_digit(&remainder, &value_2);
    last_digit = (digit < 0) ? 0 : digit;
  }

  // Sticky bit для деления:
  // Если после извлечения last_digit остаток всё ещё ненулевой,
  // значит дробная часть была строго > last_digit/10.
  // При last_digit == 5 это означает > 0.5 — всегда округляем вверх.
  if (last_digit == 5 && !is_zero(&remainder)) {
    last_digit = 6;
  }

  // ---- Bank round с защитой от переполнения ----
  int err =
      bank_round_with_scale_guard(result, &result_exp, last_digit, result_sign);
  if (err) {
    return err;
  }

  set_sign(result, result_sign);
  set_exp(result, result_exp);
  return 0;
}
