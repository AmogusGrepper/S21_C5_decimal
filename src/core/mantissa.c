#include "../s21_decimal.h"
#include "core.h"

int mantissa_cmp(s21_decimal *a, s21_decimal *b);
int mantissa_add(s21_decimal *a, s21_decimal *b, s21_decimal *result);
int mantissa_sub(s21_decimal *a, s21_decimal *b, s21_decimal *result);
int mantissa_mul10(s21_decimal *value);
int mantissa_div10(s21_decimal *value);