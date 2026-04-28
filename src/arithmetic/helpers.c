#include "helpers.h"

#include "../core/core.h"

// ========================
// ==== STATIC HELPERS ====
// ========================

/**
 * @brief Checks if banker's rounding should round up for a given digit.
 *
 * @param[in] value Pointer to the decimal.
 * @param[in] digit Next fractional digit (0–9).
 * @retval 1 Round up.
 * @retval 0 Round down.
 */
static int will_round_up(s21_decimal* value, int digit) {
  if (digit > 5) {
    return 1;
  }
  if (digit < 5) {
    return 0;
  }
  return (unsigned int)value->bits[0] & 1u;
}

/**
 * @brief Checks if the mantissa is at its maximum value (all 96 bits set).
 *
 * @param[in] value Pointer to the decimal.
 * @retval 1 Maximum.
 * @retval 0 Otherwise.
 */
static int is_mantissa_max(s21_decimal* value) {
  return (unsigned int)value->bits[0] == 0xFFFFFFFFu &&
         (unsigned int)value->bits[1] == 0xFFFFFFFFu &&
         (unsigned int)value->bits[2] == 0xFFFFFFFFu;
}

// ====================
// ==== PUBLIC API ====
// ====================

int bank_round_with_scale_guard(s21_decimal* value, int* exp, int digit,
                                int sign) {
  if (will_round_up(value, digit) && is_mantissa_max(value)) {
    if (*exp == 0) {
      return overflow_code(sign);
    }
    mantissa_div10(value, value, 0);
    --(*exp);
  }
  bank_round(value, digit);
  return 0;
}
