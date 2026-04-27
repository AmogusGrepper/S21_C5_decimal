#include <stdint.h>

#include "../s21_decimal.h"
#include "core.h"
#include <stdio.h>

void set_mantisa(s21_decimal* value, int low, int middle, int high) {
  value->bits[0] = low;
  value->bits[1] = middle;
  value->bits[2] = high;
}

int mantissa_cmp(s21_decimal* a, s21_decimal* b) {
  for (int i = 2; i >= 0; --i) {
    unsigned int wa = (unsigned int)(a->bits[i]);
    unsigned int wb = (unsigned int)(b->bits[i]);
    if (wa > wb) {
      return 1;
    }
    if (wa < wb) {
      return -1;
    }
  }

  return 0;
}

int mantissa_add(s21_decimal* a, s21_decimal* b, s21_decimal* result) {
  uint64_t carry = 0;
  for (int i = 0; i < 3; ++i) {
    uint64_t sum = carry + (uint64_t)(unsigned int)a->bits[i] +
                   (uint64_t)(unsigned int)b->bits[i];
    result->bits[i] = (int)(sum & 0xFFFFFFFF);
    carry = sum >> BITS_IN_WORD;
  }

  return (int)carry;
}

int mantissa_sub(s21_decimal* a, s21_decimal* b, s21_decimal* result) {
  int borrow = 0;
  for (int i = 0; i < 3; i++) {
    int64_t diff = (int64_t)(unsigned int)a->bits[i] -
                   (int64_t)(unsigned int)b->bits[i] - borrow;
    if (diff < 0) {
      diff += (int64_t)((uint64_t)1 << BITS_IN_WORD);
      borrow = 1;
    } else {
      borrow = 0;
    }
    result->bits[i] = (int)(unsigned int)(diff & UINT32_MAX);
  }

  return borrow;
}

int mantissa_mul10(s21_decimal* value, s21_decimal* result) {
  uint64_t carry = 0;
  for (int i = 0; i < 3; ++i) {
    uint64_t cur = (uint64_t)(unsigned int)value->bits[i] * 10 + carry;
    result->bits[i] = (int)(cur & UINT32_MAX);
    carry = cur >> BITS_IN_WORD;
  }

  return (int)carry;
}

int mantissa_mul10_n_times(s21_decimal* value, s21_decimal* result, int n) {
  *result = *value;
  while (n--) {
    int overflow = mantissa_mul10(result, result);
    if (overflow) {
      return overflow;
    }
  }
  return 0;
}

int mantissa_div10(s21_decimal* value, s21_decimal* result,
                   uint64_t initial_carry) {
  uint64_t carry = initial_carry;
  for (int i = 2; i >= 0; --i) {
    uint64_t cur =
        (carry << BITS_IN_WORD) | ((uint64_t)(unsigned int)value->bits[i]);
    result->bits[i] = (int)(cur / 10);
    carry = cur % 10;
  }

  return carry;
}

int mantissa_div10_n_times(s21_decimal* value, s21_decimal* result, int n) {
  *result = *value;
  int carry = 0;
  while (n-- > 0) {
    carry = mantissa_div10(result, result, 0);
  }
  return carry;
}
