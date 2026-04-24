#include "../s21_decimal.h"
#include "core.h"
#include <stdint.h>

// helper -> big_mantissa_mul
static void add_to_big(s21_big_decimal *result, uint64_t value, int shift) {
  uint64_t carry = value;
  for (int i = shift; i < 8 && carry != 0; i++) {
    uint64_t sum = (uint64_t)(unsigned int)result->bits[i] + carry;
    result->bits[i] = (unsigned int)(sum & 0xFFFFFFFFu);
    carry = sum >> BITS_IN_WORD;
  }
}

// helper -> big_to_decimal
int big_decimal_has_no_overflow(s21_big_decimal *src) {
  return (src->bits[4] == 0 && src->bits[5] == 0 && src->bits[6] == 0 &&
          src->bits[7] == 0);
}

// Multiplies two decimals
void big_mantissa_mul(s21_decimal *a, s21_decimal *b, s21_big_decimal *result) {
  for (int i = 0; i < 8; i++) {
    result->bits[i] = 0;
  }
  for (int i = 0; i < 3; i++) {
    for (int j = 0; j < 3; j++) {
      uint64_t mul = (uint64_t)(unsigned int)a->bits[i] *
                     (uint64_t)(unsigned int)b->bits[j];
      add_to_big(result, mul, i + j);
    }
  }
}

// Divides a big decimal mantissa by decimal mantissa
int big_mantissa_div(s21_big_decimal *a, s21_decimal *b, s21_decimal *result,
                     s21_decimal *remainder);

// Divides a big decimal mantissa by 10
int big_mantissa_div10(s21_big_decimal *value) {
  uint64_t carry = 0;
  for (int i = 7; i >= 0; --i) {
    uint64_t cur =
        (carry << BITS_IN_WORD) | ((uint64_t)(unsigned int)value->bits[i]);
    value->bits[i] = (int)(cur / 10);
    carry = cur % 10;
  }

  return (int)carry;
}

// big_decimal transfer to decimal
int big_to_decimal(s21_big_decimal *src, s21_decimal *dst) {
  int last_remainder = 0;
  int exp = 0;
  for (exp = 0; exp < S21_MAX_SCALE && !big_decimal_has_no_overflow(src);
       exp++) {
    last_remainder = big_mantissa_div10(src);
  }
  if (!big_decimal_has_no_overflow(src))
    return 1;

  dst->bits[0] = src->bits[0];
  dst->bits[1] = src->bits[1];
  dst->bits[2] = src->bits[2];
  dst->bits[3] = 0;
  bank_round(dst, last_remainder);
  set_exp(dst, exp);
  return 0;
}
