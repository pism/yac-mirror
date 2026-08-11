// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/**
 * @file interpolation_internal.h
 * @brief Defines internal basic interpolation definitions.
 *
 * This header defines internal constants and macros used
 * throughout the interpolation module of YAC. It includes
 * definitions for handling fractional masks and provides
 * utility macros to check the state of fractional mask values.
 */

#ifndef INTERPOLATION_INTERNAL_H
#define INTERPOLATION_INTERNAL_H

#include "interpolation/interpolation.h"

extern double const YAC_FRAC_MASK_UNDEF; //!< Value indicating that fractional
                                         //!< mask behavious

/**
 * @brief Test whether a fractional mask value is explicitly set.
 *
 * Evaluates to nonzero, if the value is either not a normal number
 * (e.g. NaN/Inf) or differs from ::YAC_FRAC_MASK_UNDEF.
 */
#define YAC_FRAC_MASK_VALUE_IS_SET(value) \
  (!isnormal(value) || ((value) != YAC_FRAC_MASK_UNDEF))

/**
 * @brief Test whether a fractional mask value is valid.
 *
 * Evaluates to nonzero if the value is either not a normal number,
 * or is different from both ::YAC_FRAC_MASK_UNDEF and
 * ::YAC_FRAC_MASK_NO_VALUE.
 */
#define YAC_FRAC_MASK_VALUE_IS_VALID(value) \
  (!isnormal(value) || \
   (((value) != YAC_FRAC_MASK_UNDEF) && ((value) != YAC_FRAC_MASK_NO_VALUE)))

/**
 * @brief Return the collection selection associated with an interpolation.
 *
 * The returned pointer is owned by the interpolation object; the caller
 * must not free it. If `interp` is NULL the function returns NULL.
 *
 * @param[in] interp Pointer to interpolation object (may be NULL).
 * @retval "collection selection" of the given interpolation (const)
 * @retval NULL if `interp` is NULL
 */
struct yac_collection_selection const *
yac_interpolation_get_collection_selection(
  struct yac_interpolation const * interp);

#endif // INTERPOLATION_INTERNAL_H
