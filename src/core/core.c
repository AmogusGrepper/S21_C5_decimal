#include "core.h"

int is_valid_decimal(s21_decimal* value) {
  if ((unsigned int)value->bits[3] & 0x7F00FFFFu) {
    return 0;
  }
  int scale = ((unsigned int)value->bits[3] >> 16) & 0xFF;
  return scale <= S21_MAX_SCALE;
}

int get_sign(s21_decimal* value) {
  int sign = ((value->bits[3]) >> 31 & 1);
  return sign;
}

void set_sign(s21_decimal* value, int sign) {
  value->bits[3] =
      ((unsigned int)sign << 31) | ((value->bits[3]) & 0x7fffffffu);
}

int get_exp(s21_decimal* value) {
  int exp = ((value->bits[3]) >> 16 & 0xFF);
  return exp;
}

void set_exp(s21_decimal* value, int exp) {
  value->bits[3] = (exp << 16) | ((value->bits[3]) & 0x80000000);
}

int is_zero(s21_decimal* value) {
  return (value->bits[0] == 0 && value->bits[1] == 0 && value->bits[2] == 0);
}

int align_exp(s21_decimal* a, s21_decimal* b) {
  int scale_a = get_exp(a);
  int scale_b = get_exp(b);
  int diff = scale_a - scale_b;
  if (diff > 0) {
    if (mantissa_mul10_n_times(b, b, diff) != 0) {
      return 1;
    }
    set_exp(b, scale_a);
  } else if (diff < 0) {
    if (mantissa_mul10_n_times(a, a, -diff) != 0) {
      return 1;
    }
    set_exp(a, scale_b);
  }
  return 0;
}

void bank_round(s21_decimal* value, int remainder) {
  s21_decimal one = (s21_decimal){0};
  set_mantissa(&one, 1, 0, 0);
  if (remainder > 5) {
    mantissa_add(value, &one, value);
  } else if (remainder == 5) {
    int is_odd = (unsigned int)(value->bits[0]) & 1u;
    if (is_odd == 1) {
      mantissa_add(value, &one, value);
    }
  }
}
