#include "../s21_decimal.h"
#include "core.h"

void big_mantissa_mul(s21_decimal *a, s21_decimal *b,
                             s21_big_decimal *result);
int big_mantissa_div(s21_big_decimal *a, s21_decimal *b,
                            s21_decimal *result, s21_decimal *remainder);
int big_mantissa_div10(s21_big_decimal *value);
int big_to_decimal(s21_big_decimal *src, s21_decimal *dst);
