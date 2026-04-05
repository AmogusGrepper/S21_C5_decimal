#include "core.h"

// sign
int get_sign(s21_decimal *value) {
  int sign = ((value->bits[3]) >> 31 & 1);
  return sign;
}

void set_sign(s21_decimal *value, int sign) {
  if (sign == 1) {
    value->bits[3] = value->bits[3] | (1u << 31);
  } else {
    value->bits[3] = value->bits[3] & ~(1u << 31);
  }
}

// exponent
int get_exp(s21_decimal *value) {}

void set_exp(s21_decimal *value, int scale) {}

// state
int is_zero(s21_decimal *value) {}

// compare and round
int scale_align(s21_decimal *a, s21_decimal *b) {}

void bank_round(s21_decimal *value, int remainder) {}
