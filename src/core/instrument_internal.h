// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef INSTRUMENT_INTERNAL_H
#define INSTRUMENT_INTERNAL_H

#include "instrument.h"

/**
 * @brief Start an instrumented region. Do not call directly — use the
 *        YAC_INSTRUMENT_START macro below, which supplies the source
 *        location.
 *
 * @param id   The ID of the instrumented region to start.
 * @param file Source file of the call (for diagnostics).
 * @param line Source line of the call (for diagnostics).
 * @remark This function is not thread-safe and should not be called
 *         concurrently from multiple threads (e.g. from within an OpenMP
 *         parallel region).
 * @remark Nesting of the same region ID is not allowed. If a region is
 *         started while already active — which also happens if a prior
 *         YAC_INSTRUMENT_STOP for it was skipped, e.g. by an early return —
 *         an assertion is triggered, reporting where the still-open region
 *         was started.
 */
void yac_instrument_start_impl(
  yac_instrument_region_id id, char const *file, int line);

/**
 * @brief Stop an instrumented region. Do not call directly — use the
 *        YAC_INSTRUMENT_STOP macro below, which supplies the source
 *        location.
 *
 * @param id   The ID of the instrumented region to stop.
 * @param file Source file of the call (for diagnostics).
 * @param line Source line of the call (for diagnostics).
 * @remark This function is not thread-safe and should not be called
 *         concurrently from multiple threads (e.g. from within an OpenMP
 *         parallel region).
 * @remark If the region is not the innermost currently-open one — which also
 *         happens if a YAC_INSTRUMENT_STOP for a more recently started
 *         region was skipped, e.g. by an early return — an assertion is
 *         triggered.
 */
void yac_instrument_stop_impl(
  yac_instrument_region_id id, char const *file, int line);

/**
 * @brief Enter an instrumented region.
 *
 * Must be paired with a YAC_INSTRUMENT_STOP(ID) for the same ID, reached
 * unconditionally before the enclosing function returns (no early
 * return/goto in between) — a skipped stop leaves the region open and is
 * only portable (no compiler-specific scope-guard extension is used), so it
 * is caught at runtime, not compile time: the next YAC_INSTRUMENT_START or
 * YAC_INSTRUMENT_STOP that observes the inconsistent depth reports the
 * file/line where the leaked region was opened.
 */
#define YAC_INSTRUMENT_START(ID) \
  yac_instrument_start_impl((ID), __FILE__, __LINE__)

/**
 * @brief Exit an instrumented region entered with YAC_INSTRUMENT_START(ID).
 */
#define YAC_INSTRUMENT_STOP(ID) \
  yac_instrument_stop_impl((ID), __FILE__, __LINE__)

#endif  // INSTRUMENT_INTERNAL_H