/**
 * @file s21_decimal.h
 * @brief Public API for the s21_decimal library.
 *
 * Implements a 96-bit fixed-point decimal type suitable for financial
 * calculations, following the binary representation described in the
 * project specification.
 */

#ifndef S21_DECIMAL_H_
#define S21_DECIMAL_H_

#include <stddef.h>
#include <stdint.h>

/**
 * @brief 128-bit decimal number.
 *
 * Binary layout of `bits[3]`:
 * - bits  0–15:  unused, must be zero
 * - bits 16–23:  scale (exponent), 0–28 — power of 10 dividing the mantissa
 * - bits 24–30:  unused, must be zero
 * - bit  31:     sign; 0 = positive, 1 = negative
 *
 * `bits[0]`–`bits[2]` hold the 96-bit unsigned mantissa (LSW first).
 *
 * Representable range: -79,228,162,514,264,337,593,543,950,335
 *                   to +79,228,162,514,264,337,593,543,950,335
 */
typedef struct s21_decimal {
  int bits[4];
} s21_decimal;

// ==== ARITHMETIC OPERATIONS ====

/**
 * @brief Computes `value_1 + value_2`.
 *
 * If the result does not fit in the mantissa, banker's rounding is applied.
 *
 * @param[in]  value_1 First operand
 * @param[in]  value_2 Second operand
 * @param[out] result  Sum
 * @retval 0 OK
 * @retval 1 Number too large or equal to infinity
 * @retval 2 Number too small or equal to negative infinity
 */
extern int s21_add(s21_decimal value_1, s21_decimal value_2,
                   s21_decimal *result);

/**
 * @brief Computes `value_1 - value_2`.
 *
 * If the result does not fit in the mantissa, banker's rounding is applied.
 *
 * @param[in]  value_1 Minuend
 * @param[in]  value_2 Subtrahend
 * @param[out] result  Difference
 * @retval 0 OK
 * @retval 1 Number too large or equal to infinity
 * @retval 2 Number too small or equal to negative infinity
 */
extern int s21_sub(s21_decimal value_1, s21_decimal value_2,
                   s21_decimal *result);

/**
 * @brief Computes `value_1 * value_2`.
 *
 * If the result does not fit in the mantissa, banker's rounding is applied.
 *
 * @param[in]  value_1 First operand
 * @param[in]  value_2 Second operand
 * @param[out] result  Product
 * @retval 0 OK
 * @retval 1 Number too large or equal to infinity
 * @retval 2 Number too small or equal to negative infinity
 */
extern int s21_mul(s21_decimal value_1, s21_decimal value_2,
                   s21_decimal *result);

/**
 * @brief Computes `value_1 / value_2`.
 *
 * If the result does not fit in the mantissa, banker's rounding is applied.
 *
 * @param[in]  value_1 Dividend
 * @param[in]  value_2 Divisor
 * @param[out] result  Quotient
 * @retval 0 OK
 * @retval 1 Number too large or equal to infinity
 * @retval 2 Number too small or equal to negative infinity
 * @retval 3 Division by zero
 */
extern int s21_div(s21_decimal value_1, s21_decimal value_2,
                   s21_decimal *result);

/**
 * @brief Computes `value_1 mod value_2` (remainder after truncating division).
 *
 * @param[in]  value_1 Dividend
 * @param[in]  value_2 Divisor
 * @param[out] result  Remainder
 * @retval 0 OK
 * @retval 1 Calculation error
 * @retval 2 Calculation error
 * @retval 3 Division by zero
 */
extern int s21_mod(s21_decimal value_1, s21_decimal value_2,
                   s21_decimal *result);

// ==== COMPARISON OPERATORS ====

/**
 * @brief Returns whether `a < b`.
 * @param a Left operand
 * @param b Right operand
 * @retval 1 TRUE
 * @retval 0 FALSE
 */
extern int s21_is_less(s21_decimal a, s21_decimal b);

/**
 * @brief Returns whether `a <= b`.
 * @param a Left operand
 * @param b Right operand
 * @retval 1 TRUE
 * @retval 0 FALSE
 */
extern int s21_is_less_or_equal(s21_decimal a, s21_decimal b);

/**
 * @brief Returns whether `a > b`.
 * @param a Left operand
 * @param b Right operand
 * @retval 1 TRUE
 * @retval 0 FALSE
 */
extern int s21_is_greater(s21_decimal a, s21_decimal b);

/**
 * @brief Returns whether `a >= b`.
 * @param a Left operand
 * @param b Right operand
 * @retval 1 TRUE
 * @retval 0 FALSE
 */
extern int s21_is_greater_or_equal(s21_decimal a, s21_decimal b);

/**
 * @brief Returns whether `a == b`.
 *
 * @note Positive and negative zero are considered equal.
 *
 * @param a Left operand
 * @param b Right operand
 * @retval 1 TRUE
 * @retval 0 FALSE
 */
extern int s21_is_equal(s21_decimal a, s21_decimal b);

/**
 * @brief Returns whether `a != b`.
 *
 * @note Positive and negative zero are considered equal.
 *
 * @param a Left operand
 * @param b Right operand
 * @retval 1 TRUE
 * @retval 0 FALSE
 */
extern int s21_is_not_equal(s21_decimal a, s21_decimal b);

// ==== TYPE CONVERTERS ====

/**
 * @brief Converts an `int` to s21_decimal.
 *
 * @param[in]  src Integer value to convert
 * @param[out] dst Resulting decimal
 * @retval 0 OK
 * @retval 1 Conversion error
 */
extern int s21_from_int_to_decimal(int src, s21_decimal *dst);

/**
 * @brief Converts a `float` to s21_decimal.
 *
 * Up to 7 significant decimal digits are preserved; the result is
 * rounded using banker's rounding if more digits are present.
 *
 * @param[in]  src Float value to convert
 * @param[out] dst Resulting decimal (set to 0 on error)
 * @retval 0 OK
 * @retval 1 Conversion error: value too small (0 < |src| < 1e-28),
 *           too large (|src| > 79228162514264337593543950335), or infinity
 */
extern int s21_from_float_to_decimal(float src, s21_decimal *dst);

/**
 * @brief Converts an s21_decimal to `int`.
 *
 * The fractional part is truncated toward zero before conversion.
 *
 * @param[in]  src Decimal value to convert
 * @param[out] dst Resulting integer
 * @retval 0 OK
 * @retval 1 Conversion error (value out of int range)
 */
extern int s21_from_decimal_to_int(s21_decimal src, int *dst);

/**
 * @brief Converts an s21_decimal to `float`.
 *
 * Precision may be lost due to the limited range of IEEE 754 float.
 *
 * @param[in]  src Decimal value to convert
 * @param[out] dst Resulting float
 * @retval 0 OK
 * @retval 1 Conversion error
 */
extern int s21_from_decimal_to_float(s21_decimal src, float *dst);

// ==== OTHER FUNCTIONS ====

/**
 * @brief Rounds @p value toward negative infinity (floor).
 *
 * Equivalent to `floor()` for floating-point types.
 *
 * @param[in]  value  Decimal to round
 * @param[out] result Rounded result
 * @retval 0 OK
 * @retval 1 Calculation error
 */
extern int s21_floor(s21_decimal value, s21_decimal *result);

/**
 * @brief Rounds @p value to the nearest integer (round half to even).
 *
 * @param[in]  value  Decimal to round
 * @param[out] result Rounded result
 * @retval 0 OK
 * @retval 1 Calculation error
 */
extern int s21_round(s21_decimal value, s21_decimal *result);

/**
 * @brief Truncates the fractional part of @p value toward zero.
 *
 * Trailing zeros in the fractional part are also removed.
 *
 * @param[in]  value  Decimal to truncate
 * @param[out] result Truncated result
 * @retval 0 OK
 * @retval 1 Calculation error
 */
extern int s21_truncate(s21_decimal value, s21_decimal *result);

/**
 * @brief Returns @p value multiplied by -1.
 *
 * @param[in]  value  Decimal to negate
 * @param[out] result Negated result
 * @retval 0 OK
 * @retval 1 Calculation error
 */
extern int s21_negate(s21_decimal value, s21_decimal *result);

#endif /* S21_DECIMAL_H_ */
