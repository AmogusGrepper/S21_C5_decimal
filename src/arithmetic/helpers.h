#ifndef S21_DECIMAL_ARITHMETIC_HELPERS_H_
#define S21_DECIMAL_ARITHMETIC_HELPERS_H_

#include "../s21_decimal.h"

/**
 * @brief Returns overflow code based on sign.
 *
 * @param[in] sign Sign bit (0 = positive, non-zero = negative)
 * @retval 1 Positive overflow (too large)
 * @retval 2 Negative overflow (too small)
 */
static inline int overflow_code(int sign) { return sign ? 2 : 1; }

/**
 * @brief Apply banker's rounding with a carry guard.
 *
 * Handles the "0xFFFFFFFF mantissa + round-up" case by first reducing scale
 * (div by 10) if possible; otherwise reports overflow.
 *
 * @param[in,out] value Decimal to round (mantissa only is modified).
 * @param[in,out] exp   Current scale; may be decremented if guard triggers.
 * @param[in]     digit Rounding digit (0..9).
 * @param[in]     sign  Result sign (S21_SIGN_POS/S21_SIGN_NEG) to map overflow.
 *
 * @retval 0 Success
 * @retval 1 Overflow for positive result
 * @retval 2 Overflow for negative result
 */
int bank_round_with_scale_guard(s21_decimal* value, int* exp, int digit,
                                int sign);

#endif