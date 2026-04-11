#include "core.h"

// sign
int get_sign(s21_decimal *value) {
  int sign = ((value->bits[3]) >> 31 & 1);
  return sign;
}

// set sign
void set_sign(s21_decimal *value, int sign) {
  value->bits[3] =
      ((unsigned int)sign << 31) | ((value->bits[3]) & 0x7fffffffu);
}

// exponent
int get_exp(s21_decimal *value) {
  int exp = ((value->bits[3]) >> 16 & 0xFF);
  return exp;
}

// set exponent
void set_exp(s21_decimal *value, int exp) {
  value->bits[3] = (exp << 16) | ((value->bits[3]) & 0x80000000);
}

// state
int is_zero(s21_decimal *value) {
  return (value->bits[0] == 0 && value->bits[1] == 0 && value->bits[2] == 0);
}

// compare and round
int align_exp(s21_decimal *a, s21_decimal *b) {
  int scale_a = get_exp(a);
  int scale_b = get_exp(b);
  if (scale_a < scale_b) {
    int diff = scale_b - scale_a;
    if (mantissa_mul10_n_times(a, a, diff) != 0) {
      return 1;
    }
    set_exp(a, scale_b);
  } else if (scale_b < scale_a) {
    int diff = scale_a - scale_b;
    if (mantissa_mul10_n_times(b, b, diff) != 0) {
      return 1;
    }
    set_exp(b, scale_a);
  }
  return 0;
}

// helper -> bank round (plus one to mantissa)
static void add_one_to_mantissa(s21_decimal *value) {
  unsigned int old_low = value->bits[0];
  value->bits[0] = value->bits[0] + 1;
  if (value->bits[0] < old_low) {
    unsigned int old_mid = value->bits[1];
    value->bits[1] = value->bits[1] + 1;
    if (value->bits[1] < old_mid) {
      value->bits[2] = value->bits[2] + 1;
    }
  }
}

// bank round
void bank_round(s21_decimal *value, int remainder) {
  if (remainder > 5) {
    add_one_to_mantissa(value);
  } else if (remainder == 5) {
    int last_digit = value->bits[0] % 10;
    if (last_digit % 2 == 1) {
      add_one_to_mantissa(value);
    }
  }
}
