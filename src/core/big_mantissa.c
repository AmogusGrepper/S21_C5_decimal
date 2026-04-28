#include <stdint.h>

#include "../s21_decimal.h"
#include "core.h"

// ========================
// ==== STATIC HELPERS ====
// ========================

// helper -> big_decimal_mul
static void add_to_big(s21_big_decimal* result, uint64_t addend, int shift) {
  uint64_t carry = addend;
  for (int i = shift; i < 8 && carry != 0; i++) {
    uint64_t sum = (uint64_t)(unsigned int)result->bits[i] + carry;
    result->bits[i] = (unsigned int)(sum & 0xFFFFFFFFu);
    carry = sum >> BITS_IN_WORD;
  }
}

static int get_big_bit(const s21_big_decimal* v, int idx) {
  int word = idx / 32;
  int bit = idx % 32;
  return ((v->bits[word] >> bit) & 1u);
}

static void big_shift_left1(s21_big_decimal* v) {
  unsigned int carry = 0;
  for (int i = 0; i < 8; i++) {
    unsigned int next_carry = (v->bits[i] >> 31) & 1u;
    v->bits[i] = (v->bits[i] << 1) | carry;
    carry = next_carry;
  }
}

static void big_sub_inplace(s21_big_decimal* a, const s21_big_decimal* b) {
  uint64_t borrow = 0;
  for (int i = 0; i < 8; i++) {
    uint64_t ai = (uint64_t)(unsigned int)a->bits[i];
    uint64_t bi = (uint64_t)(unsigned int)b->bits[i];
    uint64_t sub = bi + borrow;
    if (ai >= sub) {
      a->bits[i] = (unsigned int)(ai - sub);
      borrow = 0;
    } else {
      a->bits[i] = (unsigned int)((ai + ((uint64_t)1 << 32)) - sub);
      borrow = 1;
    }
  }
}

static void big_set_bit(s21_big_decimal* v, int idx) {
  int word = idx / 32;
  int bit = idx % 32;
  v->bits[word] |= (1u << bit);
}

// ==================
// ==== CORE API ====
// ==================

// helper -> big_decimal_to_decimal
int big_decimal_has_no_overflow(s21_big_decimal* value) {
  return (value->bits[3] == 0 && value->bits[4] == 0 && value->bits[5] == 0 &&
          value->bits[6] == 0 && value->bits[7] == 0);
}

int big_decimal_add(s21_big_decimal* a, s21_big_decimal* b, s21_big_decimal* result) {
  uint64_t carry = 0;
  for (int i = 0; i < 8; ++i) {
    uint64_t sum = carry + (uint64_t)(unsigned int)a->bits[i] +
                   (uint64_t)(unsigned int)b->bits[i];
    result->bits[i] = (int)(sum & 0xFFFFFFFF);
    carry = sum >> BITS_IN_WORD;
  }

  return (int)carry;
}

int big_decimal_sub(s21_big_decimal* a, s21_big_decimal* b, s21_big_decimal* result) {
  int borrow = 0;
  for (int i = 0; i < 8; i++) {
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

// multiplies two decimals into a 256-bit product
void big_decimal_mul(s21_decimal* a, s21_decimal* b, s21_big_decimal* result) {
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

int big_decimal_mul10(s21_big_decimal* src, s21_big_decimal* dst) {
  uint64_t carry = 0;
  for (int i = 0; i < 8; ++i) {
    uint64_t cur = (uint64_t)(unsigned int)src->bits[i] * 10 + carry;
    dst->bits[i] = (int)(cur & UINT32_MAX);
    carry = cur >> BITS_IN_WORD;
  }

  return (int)carry;
}

int big_decimal_mul10_n_times(s21_big_decimal* value, s21_big_decimal* result,
                              int n) {
  *result = *value;
  while (n--) {
    int overflow = big_decimal_mul10(result, result);
    if (overflow) {
      return overflow;
    }
  }
  return 0;
}

// divides a 256-bit decimal by a 96-bit decimal
int big_decimal_div(s21_big_decimal* a, s21_decimal* b, s21_decimal* result,
                    s21_decimal* remainder) {
  if (is_zero(b)) {
    return 1;
  }

  s21_big_decimal divisor = {0};
  divisor.bits[0] = (unsigned int)b->bits[0];
  divisor.bits[1] = (unsigned int)b->bits[1];
  divisor.bits[2] = (unsigned int)b->bits[2];

  s21_big_decimal q = {0};
  s21_big_decimal r = {0};

  for (int bit = 255; bit >= 0; --bit) {
    big_shift_left1(&r);
    r.bits[0] |= (unsigned int)get_big_bit(a, bit);
    if (big_decimal_cmp(&r, &divisor) >= 0) {
      big_sub_inplace(&r, &divisor);
      big_set_bit(&q, bit);
    }
  }

  // quotient overflow (must fit 96-bit)
  if (q.bits[3] || q.bits[4] || q.bits[5] || q.bits[6] || q.bits[7]) {
    return 2;
  }

  *result = (s21_decimal){0};
  result->bits[0] = (int)q.bits[0];
  result->bits[1] = (int)q.bits[1];
  result->bits[2] = (int)q.bits[2];

  *remainder = (s21_decimal){0};
  remainder->bits[0] = (int)r.bits[0];
  remainder->bits[1] = (int)r.bits[1];
  remainder->bits[2] = (int)r.bits[2];
  return 0;
}

// divides a 256-bit decimal by 10 in place
int big_decimal_div10(s21_big_decimal* value) {
  uint64_t carry = 0;
  for (int i = 7; i >= 0; --i) {
    uint64_t cur =
        (carry << BITS_IN_WORD) | ((uint64_t)(unsigned int)value->bits[i]);
    value->bits[i] = (int)(cur / 10);
    carry = cur % 10;
  }

  return (int)carry;
}

// reduces 256-bit value to 96 bits; applies banker's round on the last dropped digit
int big_decimal_to_decimal(s21_big_decimal* src, s21_decimal* dst) {
  int last_remainder = 0;
  int exp = 0;
  for (exp = 0; exp < S21_MAX_SCALE && !big_decimal_has_no_overflow(src);
       exp++) {
    last_remainder = big_decimal_div10(src);
  }
  if (!big_decimal_has_no_overflow(src)) {
    return 1;
  }

  dst->bits[0] = src->bits[0];
  dst->bits[1] = src->bits[1];
  dst->bits[2] = src->bits[2];
  dst->bits[3] = 0;
  bank_round(dst, last_remainder);
  set_exp(dst, exp);
  return 0;
}

void decimal_to_big_decimal(s21_decimal* src, s21_big_decimal* dst) {
  *dst = (s21_big_decimal){0};
  dst->bits[0] = (unsigned int)src->bits[0];
  dst->bits[1] = (unsigned int)src->bits[1];
  dst->bits[2] = (unsigned int)src->bits[2];
}

int big_decimal_cmp(const s21_big_decimal* a, const s21_big_decimal* b) {
  for (int i = 7; i >= 0; --i) {
    if (a->bits[i] > b->bits[i]) {
      return 1;
    }
    if (a->bits[i] < b->bits[i]) {
      return -1;
    }
  }
  return 0;
}
