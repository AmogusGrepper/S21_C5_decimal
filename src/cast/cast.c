#include <math.h>
#include <stdio.h>

#include "../core/core.h"
#include "../s21_decimal.h"

/**
 * @brief Parses float into mantissa and scale.
 *
 * Uses scientific notation with fixed precision.
 *
 * @param[in]  abs_src       Absolute float value
 * @param[out] mantissa_val  Extracted mantissa
 * @param[out] scale         Extracted scale
 */
static void parse_float_string(float abs_src, unsigned long long* mantissa_val,
                               int* scale) {
  char buf[64];
  snprintf(buf, sizeof(buf), "%.9e", (double)abs_src);

  *mantissa_val = 0;
  int i = 0;
  for (; buf[i] && buf[i] != 'e'; i++) {
    if (buf[i] == '.') {
      continue;
    }
    *mantissa_val = *mantissa_val * 10 + (unsigned long long)(buf[i] - '0');
  }

  // parse exponent
  int e = 0, e_sign = 1;
  i++;
  if (buf[i] == '+') {
    i++;
  } else if (buf[i] == '-') {
    e_sign = -1;
    i++;
  }
  for (; buf[i]; i++) {
    e = e * 10 + (buf[i] - '0');
  }
  e *= e_sign;

  *scale = 9 - e;
}

int s21_from_int_to_decimal(int src, s21_decimal* dst) {
  if (dst == NULL) {
    return 1;
  }

  *dst = (s21_decimal){0};

  int sign = src < 0 ? S21_SIGN_NEG : S21_SIGN_POS;
  set_sign(dst, sign);

  unsigned int mantissa = 0;
  if (sign == S21_SIGN_NEG) {
    if (src == INT_MIN) {
      mantissa = (unsigned int)(-(src + 1)) + 1;
    } else {
      mantissa = (unsigned int)(-src);
    }
  } else {
    mantissa = (unsigned int)src;
  }

  set_mantissa(dst, mantissa, 0, 0);
  set_exp(dst, 0);

  return 0;
}

int s21_from_float_to_decimal(float src, s21_decimal* dst) {
  if (dst == NULL) {
    return 1;
  }

  *dst = (s21_decimal){0};

  // inf/nan check
  s21_float_bits fb;
  fb.f = src;
  if (((fb.bits >> 23) & 0xFF) == 0xFF) {
    return 1;
  }

  if (src == 0.0f) {
    set_sign(dst, (fb.bits >> 31) ? S21_SIGN_NEG : S21_SIGN_POS);
    return 0;
  }

  // bounds check
  float abs_src = fabsf(src);
  if (abs_src >= 7.9228162514264337593543950335e28f) {
    return 1;
  }
  if (abs_src < 1e-28f) {
    return 1;
  }

  int sign = (int)((fb.bits >> 31) & 1);

  // 7 significant digits as string -> mantissa and scale
  unsigned long long mantissa_val = 0;
  int scale = 0;
  parse_float_string(abs_src, &mantissa_val, &scale);

  // trim from 10 sig digits to 7, also reducing scale to <=28 if needed
  {
    int trim = 3;
    if (scale - trim > 28) {
      trim = scale - 28;
    }

    unsigned long long divisor = 1;
    for (int j = 0; j < trim; j++) {
      divisor *= 10;
    }

    unsigned long long rem = mantissa_val % divisor;
    mantissa_val /= divisor;
    scale -= trim;

    unsigned long long half = divisor / 2;
    if (rem > half || (rem == half && (mantissa_val & 1u))) {
      mantissa_val++;
    }
    // carry: rounding caused one extra digit
    if (mantissa_val >= 10000000u) {
      mantissa_val /= 10;
      scale++;
    }
  }

  set_mantissa(dst, (unsigned int)mantissa_val, 0, 0);

  // scale < 0: mantissa needs to grow by 10^(-scale)
  if (scale < 0) {
    if (mantissa_mul10_n_times(dst, dst, -scale)) {
      return 1;
    }
    scale = 0;
  }

  set_exp(dst, scale);
  set_sign(dst, sign);

  return 0;
}

int s21_from_decimal_to_int(s21_decimal src, int* dst) {
  if (dst == NULL) {
    return 1;
  }
  if (!is_valid_decimal(&src)) {
    return 1;
  }

  // exp to 0
  s21_decimal copy = src;
  int exp = get_exp(&copy);
  if (exp > 0) {
    mantissa_div10_n_times(&copy, &copy, exp);
  }

  // overflow check
  if ((unsigned int)copy.bits[1] != 0 || (unsigned int)copy.bits[2] != 0) {
    return 1;
  }

  int sign = get_sign(&copy);
  unsigned int result = (unsigned int)copy.bits[0];

  // bounds check
  if (sign == S21_SIGN_POS && result > (unsigned int)INT_MAX) {
    return 1;
  }
  if (sign == S21_SIGN_NEG && result > (unsigned int)INT_MAX + 1u) {
    return 1;
  }

  *dst = (sign == S21_SIGN_NEG) ? -(int)result : (int)result;
  return 0;
}

int s21_from_decimal_to_float(s21_decimal src, float* dst) {
  if (dst == NULL) {
    return 1;
  }
  if (!is_valid_decimal(&src)) {
    return 1;
  }

  // mantissa with exp
  double result = (double)(unsigned int)src.bits[0] +
                  (double)(unsigned int)src.bits[1] * pow(2.0, 32) +
                  (double)(unsigned int)src.bits[2] * pow(2.0, 64);

  result /= pow(10.0, get_exp(&src));

  // sign
  if (get_sign(&src) == S21_SIGN_NEG) {
    result *= -1;
  }

  // overflow
  *dst = (float)result;
  if (isinf(*dst)) {
    return 1;
  }

  return 0;
}
