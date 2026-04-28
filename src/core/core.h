#ifndef S21_DECIMAL_CORE_H_
#define S21_DECIMAL_CORE_H_

#include <limits.h>
#include <stdint.h>

#include "../s21_decimal.h"

/**
 * @file s21_decimal_core.h
 * @brief Internal utilities for s21_decimal: sign, exponent, mantissa
 * operations.
 */

#define S21_MAX_SCALE 28 /**< Maximum allowed decimal scale (exponent) */
#define S21_SIGN_POS 0   /**< Positive sign constant */
#define S21_SIGN_NEG 1   /**< Negative sign constant */
#define BITS_IN_WORD (sizeof(int) * CHAR_BIT) /**< Bit width of one word */

/**
 * @brief Extended 256-bit decimal representation for intermediate calculations.
 */
typedef struct {
  unsigned int bits[8]; /**< 8 x 32-bit words, LSW first */
} s21_big_decimal;

/**
 * @brief Union for reinterpreting float bits without undefined behavior.
 */
typedef union {
  float f;           /**< Float value */
  unsigned int bits; /**< Raw bit representation */
} s21_float_bits;

// ==================
// ==== VALIDATE ====
// ==================

/**
 * @brief Checks whether a decimal conforms to the specification.
 *
 * Verifies that unused bits in bits[3] are zero and the scale is within 0–28.
 *
 * @param[in] value Pointer to the decimal to validate.
 * @retval 1 Valid
 * @retval 0 Invalid
 */
extern int is_valid_decimal(s21_decimal* value);

// ==============
// ==== SIGN ====
// ==============

/**
 * @brief Return the int sign from decimal value
 *
 * @param[in] value Pointer to decimal
 * @retval S21_SIGN_POS (0) Value is positive
 * @retval S21_SIGN_NEG (1) Value is negative
 */
extern int get_sign(s21_decimal* value);

/**
 * @brief Set the sign to the decimal value
 *
 * @param[out] value Pointer to decimal to modify
 * @param[in]  sign Sign to set: @ref S21_SIGN_POS or @ref S21_SIGN_NEG
 */
extern void set_sign(s21_decimal* value, int sign);

// ==================
// ==== EXPONENT ====
// ==================

/**
 * @brief Return the exponent of the decimal value.
 *
 * @param[in] value Pointer to decimal
 * @return int Exponent in range [0, @ref S21_MAX_SCALE]
 */
extern int get_exp(s21_decimal* value);

/**
 * @brief Set the exponent to the decimal value.
 *
 * @param[out] value Pointer to decimal to modify
 * @param[in]  exp New exponent value; must be in range [0, @ref
 * S21_MAX_SCALE]
 */
extern void set_exp(s21_decimal* value, int exp);

// ===============
// ==== STATE ====
// ===============

/**
 * @brief Checks whether mantissa of decimal value is zero.
 *
 * Does not checks exponent or sign, only the mantissa
 *
 * @param[in] value
 * @retval 1 Mantissa is zero
 * @retval 0 Mantissa is non-zero
 */
extern int is_zero(s21_decimal* value);

// =======================================
// ==== MANTISSA COMPARE & ARITHMETIC ====
// =======================================

/**
 * @brief Set the mantissa (low, middle, high 32-bit words) of a decimal value.
 *
 * Does not set sign or exponent, only the mantissa words.
 *
 * @param[out] value Pointer to decimal to modify
 * @param[in]  low    Low 32 bits of mantissa
 * @param[in]  middle Middle 32 bits of mantissa
 * @param[in]  high   High 32 bits of mantissa
 */
extern void set_mantissa(s21_decimal* value, int low, int middle, int high);

/**
 * @brief Compare mantissas of two decimals, ignoring sign and exponent
 *
 * @param[in] a First operand
 * @param[in] b Second operand
 * @retval -1 a < b
 * @retval 0 a == b
 * @retval 1 a > b
 */
extern int mantissa_cmp(s21_decimal* a, s21_decimal* b);

/**
 * @brief Adds mantissas of two decimal and store result.
 *
 * Sign and scale of operands are ignored; the caller is responsible
 * for aligning scales before calling.
 *
 * @param[in] a First operand
 * @param[in] b Second operand
 * @param[out] result Destination for the sum
 * @return int Carry value: 0 if no overflow, positive - highest int carry
 */
extern int mantissa_add(s21_decimal* a, s21_decimal* b, s21_decimal* result);

/**
 * @brief Subtracts mantissa of @p b from @p a and stores the result.
 *
 * @pre mantissa(a) >= mantissa(b) — caller must ensure no borrow underflow.
 *
 * @param[in]  a      Minuend
 * @param[in]  b      Subtrahend
 * @param[out] result Destination for the difference
 * @retval 0 Success
 * @retval !=0 Underflow (a < b)
 */
extern int mantissa_sub(s21_decimal* a, s21_decimal* b, s21_decimal* result);

/**
 * @brief Divides the mantissa of @p value by 10 in place.
 *
 * @param[in]  value  Source decimal
 * @param[out] result Result of value / 10
 * @return Remainder (0–9) of the division
 */
extern int mantissa_div10(s21_decimal* value, s21_decimal* result,
                          uint64_t initial_carry);

/**
 * @brief Divides the mantissa of @p value by 10^n in place.
 *
 * Performs the division n times in sequence.
 *
 * @param[in]  value  Source decimal
 * @param[out] result Result of value / 10^n
 * @param[in]  n      Exponent; must be >= 0
 * @return Remainder (0–9) of the last division step
 */
extern int mantissa_div10_n_times(s21_decimal* value, s21_decimal* result,
                                  int n);

/**
 * @brief Multiplies the mantissa of @p value by 10.
 *
 * @param[in]  value  Source decimal
 * @param[out] result Result of value × 10
 * @retval 0 Success
 * @retval 1 Overflow
 */
extern int mantissa_mul10(s21_decimal* value, s21_decimal* result);

/**
 * @brief Multiplies the mantissa of @p value by 10^n.
 *
 * @param[in]  value  Source decimal
 * @param[out] result Result of value × 10^n
 * @param[in]  n      Exponent; must be >= 0
 * @retval 0 Success
 * @retval !=0 Overflow at some intermediate step
 */
extern int mantissa_mul10_n_times(s21_decimal* value, s21_decimal* result,
                                  int n);

// ==========================
// ==== BIG DECIMAL OPS ====
// ==========================

/**
 * @brief Check if upper bits of big decimal are zero (no overflow).
 *
 * @param[in] value Big decimal value
 * @return 1 if no overflow, 0 otherwise
 */
extern int big_decimal_has_no_overflow(s21_big_decimal* value);

/**
 * @brief Adds two big decimal numbers.
 *
 * Sign and scale are not handled.
 *
 * @param[in]  a      First addend
 * @param[in]  b      Second addend
 * @param[out] result Sum
 * @retval 0 OK
 * @retval 1 Overflow
 */
extern int big_decimal_add(s21_big_decimal* a, s21_big_decimal* b,
                           s21_big_decimal* result);

/**
 * @brief Subtracts one big decimal number from another.
 *
 * The caller must guarantee that @p a >= @p b.
 * Sign and scale are not handled.
 *
 * @param[in]  a      Minuend
 * @param[in]  b      Subtrahend
 * @param[out] result Difference
 * @retval 0 OK
 * @retval 1 Error
 */
extern int big_decimal_sub(s21_big_decimal* a, s21_big_decimal* b,
                           s21_big_decimal* result);

/**
 * @brief Multiplies two decimals and stores the 256-bit result.
 *
 * Used internally before normalization. Ignores sign and scale.
 *
 * @param[in]  a      First operand
 * @param[in]  b      Second operand
 * @param[out] result 256-bit product
 */
extern void big_decimal_mul(s21_decimal* a, s21_decimal* b,
                            s21_big_decimal* result);

/**
 * @brief Multiplies a 256-bit decimal by 10.
 *
 * @param[in]  src Source value
 * @param[out] dst Result (may point to the same location as src)
 * @retval 0 OK
 * @retval 1 Overflow (carry beyond the 8th word)
 */
extern int big_decimal_mul10(s21_big_decimal* src, s21_big_decimal* dst);

/**
 * @brief Multiply a big decimal by 10^n in place.
 *
 * Intended for scaling mantissas during comparisons and normalization.
 *
 * @param[in,out] v Big decimal value
 * @param[in] n Number of times to multiply by 10; must be >= 0
 */
extern int big_decimal_mul10_n_times(s21_big_decimal* value,
                                     s21_big_decimal* result, int n);

/**
 * @brief Divides a 256-bit decimal by a 96-bit decimal.
 *
 * @param[in]  a         Dividend (256-bit)
 * @param[in]  b         Divisor (96-bit); must not be zero
 * @param[out] result    Quotient as s21_decimal
 * @param[out] remainder Remainder as s21_decimal
 * @retval 0 Success
 * @retval 1 Division by zero
 * @retval 2 Quotient overflow (does not fit in 96 bits)
 */
extern int big_decimal_div(s21_big_decimal* a, s21_decimal* b,
                           s21_decimal* result, s21_decimal* remainder);

/**
 * @brief Divides a 256-bit decimal mantissa by 10 in place.
 *
 * @param[in,out] value Decimal to divide; modified in place
 * @return Remainder (0–9) of the division
 */
extern int big_decimal_div10(s21_big_decimal* value);

/**
 * @brief Converts a 256-bit decimal to a 96-bit s21_decimal.
 *
 * @param[in]  src Source 256-bit value
 * @param[out] dst Destination 96-bit decimal
 * @retval 0 Success
 * @retval 1 Overflow (high bits of src are non-zero)
 */
extern int big_decimal_to_decimal(s21_big_decimal* src, s21_decimal* dst);

/**
 * @brief Converts a 96-bit s21_decimal to a 256-bit decimal.
 *
 * @param[in]  src Source 96-bit s21_decimal
 * @param[out] dst Destination 256-bit s21_big_decimal
 */
extern void decimal_to_big_decimal(s21_decimal* src, s21_big_decimal* dst);

/**
 * @brief Compare two 256-bit big decimals.
 *
 * @param[in] a First operand
 * @param[in] b Second operand
 * @retval -1 a < b
 * @retval 0 a == b
 * @retval 1 a > b
 */
extern int big_decimal_cmp(const s21_big_decimal* a, const s21_big_decimal* b);

// =========================
// ==== COMPARE & ROUND ====
// =========================

/**
 * @brief Aligns scales of two decimals by multiplying the one with lesser
 * scale.
 *
 * Modifies the operand with the smaller scale in place so that
 * both share the same exponent before arithmetic.
 *
 * @param[in,out] a First operand
 * @param[in,out] b Second operand
 * @retval 0 Success
 * @retval 1 Overflow during scale alignment (result exceeds 96 bits)
 */
extern int align_exp(s21_decimal* a, s21_decimal* b);

/**
 * @brief Applies banker's rounding (round half to even) to a decimal.
 *
 * Used after division to reduce scale while minimizing cumulative error.
 *
 * @param[in,out] value     Decimal to round; modified in place
 * @param[in]     remainder Last discarded digit (0–9)
 */
extern void bank_round(s21_decimal* value, int remainder);

#endif /* S21_DECIMAL_CORE_H_ */
