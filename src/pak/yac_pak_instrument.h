// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef YAC_PAK_INSTRUMENT_H
#define YAC_PAK_INSTRUMENT_H

/**
 * @file yac_pak_instrument.h
 * @brief Bridge that turns YAC core instrumentation regions (see \ref
 *        instrument.h) into nested \ref YAC_PAK_EVENT_TYPE_REGION trace
 *        events, with the region name in the \c field column and no limit on
 *        nesting depth.
 *
 * The core callbacks are process-global, so the bridge scopes them to a
 * single PUT/GET or enddef window (begin/end): only one window is ever active
 * at a time, which keeps the events attributed to the right YAC PAK instance.
 */

#include "yac_pak.h"  // struct yac_pak, yac_pak_trace_level_t

/**
 * @brief Begin a tracing window: record instrumented core regions
 *        until the matching \ref yac_pak_instrument_end as \ref
 *        YAC_PAK_EVENT_TYPE_REGION events on \p pak.
 *
 * No-op unless region tracing at \p level is enabled (see \ref
 * yac_pak_region_trace_is_enabled). Must be paired with \ref
 * yac_pak_instrument_end. \p component and \p grid are not copied and must
 * stay valid until then.
 *
 * @param[in] pak       Target YAC PAK instance (may be NULL).
 * @param[in] level     Event category for the region events. Callers pass
 *                      \ref YAC_PAK_TRACE_LEVEL_REGIONS. Any extra phase
 *                      condition (e.g. \c YAC_PAK_TRACE_SETUP) is applied by
 *                      the caller.
 * @param[in] component Component context (may be NULL).
 * @param[in] grid      Grid context (may be NULL).
 */
void yac_pak_instrument_begin(
  struct yac_pak * pak, yac_pak_trace_level_t level,
  char const * component, char const * grid);

/**
 * @brief End the window opened by \ref yac_pak_instrument_begin (clears the
 *        callbacks). Safe to call unconditionally: no-op if begin did not
 *        register anything.
 */
void yac_pak_instrument_end(void);

#endif // YAC_PAK_INSTRUMENT_H
