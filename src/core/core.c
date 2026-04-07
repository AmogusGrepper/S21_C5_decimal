#include "core.h"

// sign
int get_sign(s21_decimal *value) {
  int sign = ((value->bits[3]) >> 31 & 1);
  return sign;
}

void set_sign(s21_decimal *value, int sign) {
  value->bits[3] = ((unsigned int)sign << 31) | ((value->bits[3]) & 0x7fffffff);
}

// exponent
int get_exp(s21_decimal *value) {
  int exp = ((value->bits[3]) >> 16 & 0xFF);
  return exp;
}

void set_exp(s21_decimal *value, int exp) {
  value->bits[3] = (exp << 16) | ((value->bits[3]) & 0x80000000);
}

// state
int is_zero(s21_decimal *value) {
  return (value->bits[0] == 0 && value->bits[1] == 0 && value->bits[2] == 0);
}

// compare and round
int align_exp(s21_decimal *a, s21_decimal *b) { return 0; }

void bank_round(s21_decimal *value, int remainder) {}
