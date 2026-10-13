// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef INSTRUMENT_H
#define INSTRUMENT_H

// YAC PUBLIC HEADER START

#define YAC_INSTRUMENT_REGION_TABLE \
  X(DIST_GRID_PAIR_NEW,       "distributed grid pair generation") \
  X(DIST_GRID_PAIR_DECOMP,    "distributed grid pair decomposition") \
  X(DIST_GRID_PAIR_REDIST,    "distributed grid pair redistribution") \
  X(DIST_GRID_PAIR_POINT_SEARCH,      "distributed grid pair point search") \
  X(DIST_GRID_PAIR_POINT_SEARCH_GC,   "distributed grid pair point search " \
                                      "(great circle edges)") \
  X(DIST_GRID_PAIR_NNN_SEARCH,        "distributed grid pair " \
                                      "n-nearest-neighbour search") \
  X(DIST_GRID_PAIR_BND_CIRCLE_SEARCH, "distributed grid pair " \
                                      "bounding circle search") \
  X(DIST_GRID_PAIR_DNN_SEARCH,        "distributed grid pair " \
                                      "distance-nearest-neighbour search") \
  X(DIST_GRID_PAIR_CELL_SEARCH,       "distributed grid pair cell search") \
  X(DIST_GRID_PAIR_AUX_GRID,          "distributed grid pair " \
                                      "auxiliary grid generation") \
  X(DIST_GRID_PAIR_RELOCATE_POINTS,   "distributed grid pair " \
                                      "point pair relocation") \
  X(DIST_GRID_GLOBAL_TO_LOCAL,        "distributed grid " \
                                      "global to local id conversion") \
  X(GEN_PROC_SPHERE_PART,     "process sphere part generation") \
  X(COMPUTE_TGT_FIELD,        "target field computation (SpMV)") \
  X(COMPUTE_TGT_FIELD_DIRECT, "target field computation (direct copy)") \
  X(INTERP_SEARCH,            "interpolation search (method stack)") \
  X(INTERP_SEARCH_AVG,        "interpolation search (average)") \
  X(INTERP_SEARCH_NCC,        "interpolation search (nearest corner cells)") \
  X(INTERP_SEARCH_NNN,        "interpolation search (n-nearest-neighbour)") \
  X(INTERP_SEARCH_1NN,        "interpolation search (nearest-neighbour)") \
  X(INTERP_SEARCH_ZERO,       "interpolation search (zero)") \
  X(INTERP_SEARCH_DNN,        "interpolation search " \
                              "(distance-nearest-neighbour)") \
  X(INTERP_SEARCH_CONSERV_1ST,"interpolation search " \
                              "(1st order conservative)") \
  X(INTERP_SEARCH_CONSERV_2ND,"interpolation search " \
                              "(2nd order conservative)") \
  X(INTERP_SEARCH_FIXED,      "interpolation search (fixed value)") \
  X(INTERP_SEARCH_FILE,       "interpolation search (user file)") \
  X(INTERP_SEARCH_CHECK,      "interpolation search (check)") \
  X(INTERP_SEARCH_HCSBB,      "interpolation search (Bernstein Bezier)") \
  X(INTERP_SEARCH_CREEP,      "interpolation search (creep)") \
  X(INTERP_SEARCH_CALLBACK,   "interpolation search (user callback)") \
  X(INTERP_SEARCH_SPMAP,      "interpolation search (source to target map)") \
  X(INTERP_EXCHANGE_SETUP,    "interpolation exchange setup") \
  X(INTERP_EXCHANGE_SETUP_RAW,"interpolation exchange setup (raw)") \
  X(INTERP_EXCHANGE_CLASSIFY, "interpolation exchange classification") \
  X(INTERP_EXCHANGE_REDIST,   "interpolation exchange " \
                              "stencil redistribution") \
  X(INTERP_EXCHANGE_REDIST_GEN, "interpolation exchange " \
                              "redistribution generation") \
  X(INTERP_WEIGHTS_WRITE,     "interpolation weight file output") \

typedef enum {
#define X(id, name) YAC_INSTR_##id,
  YAC_INSTRUMENT_REGION_TABLE
#undef X
  YAC_INSTR_REGION_COUNT
} yac_instrument_region_id;

/**
 * Called once per region ID, the first time it is entered (lazy
 * registration). Return value is opaque to YAC; handed back
 * unchanged on every subsequent start/stop for that ID.
 * @param[in] id The region ID being entered.
 * @param[in] user_data The user_data pointer passed to
 *                      \ref yac_instrument_set_callbacks.
 * @return An opaque handle for this region ID, to be passed to the
 *         start/stop callbacks.
 * @remark This function will not be called concurrently from multiple threads
 *         (e.g. from within an OpenMP parallel region).
 */
typedef void *(*yac_instrument_create_cb)(int id, void *user_data);

/**
 * Called when a region is entered.
 * @param[in] id The region ID being entered.
 * @param[in] region_handle The opaque handle returned by the create callback
 *                          for this region ID.
 * @param[in] depth The nesting level of this region.
 * @param[in] user_data The user_data pointer passed to
 *                      \ref yac_instrument_set_callbacks.
 * @remark This function will not be called concurrently from multiple threads
 *         (e.g. from within an OpenMP parallel region).
 */
typedef void (*yac_instrument_start_cb)(int id,
                                        void *region_handle,
                                        int depth,
                                        void *user_data);

/**
 * Called when a region is exited.
 * @param[in] id The region ID being exited.
 * @param[in] region_handle The opaque handle returned by the create callback
 *                          for this region ID.
 * @param[in] depth The nesting level of this region.
 * @param[in] user_data The user_data pointer passed to
 *                      \ref yac_instrument_set_callbacks.
 * @remark This function will not be called concurrently from multiple threads
 *         (e.g. from within an OpenMP parallel region).
 */
typedef void (*yac_instrument_stop_cb)(int id,
                                       void *region_handle,
                                       int depth,
                                       void *user_data);

/**
 * Called when a region is destroyed.
 * @param[in] id The region ID being destroyed.
 * @param[in] region_handle The opaque handle returned by the create callback
 *                          for this region ID.
 * @param[in] user_data The user_data pointer passed to
 *                      \ref yac_instrument_set_callbacks.
 * @remark This function will not be called concurrently from multiple threads
 *         (e.g. from within an OpenMP parallel region).
 */
typedef void (*yac_instrument_destroy_cb)(int id,
                                          void *region_handle,
                                          void *user_data);

/**
 * Register callbacks for instrumentation. If at least one of `start_cb` or
 * `stop_cb` is provided, instrumentation is enabled. If both are `NULL`,
 * instrumentation is disabled and all other callbacks/user_data must be `NULL`
 * as well. Violating this will trigger an assertion.
 *
 * If instrumentation was enabled before this call, the destroy callback will
 * be called for all region IDs that were created, if a destroy callback was
 * set. Additionally, it will be checked that no regions are currently
 * active/open, because changing the callbacks while regions are active would
 * leave the instrumentation state inconsistent and could lead to memory leaks
 * (e.g. if the destroy callback is changed while regions are still active,
 * the handles owned by the previous registration would never be destroyed).
 * @remark This function will not be called concurrently from multiple threads
 *         (e.g. from within an OpenMP parallel region).
 */
void yac_instrument_set_callbacks(yac_instrument_create_cb create_cb,
                                  yac_instrument_start_cb start_cb,
                                  yac_instrument_stop_cb stop_cb,
                                  yac_instrument_destroy_cb destroy_cb,
                                  void *user_data);

/**
 * Clear all registered callbacks. Should be called by the user, if callbacks
 * were set before with \ref yac_instrument_set_callbacks, to avoid dangling
 * pointers when the user-defined callbacks are no longer valid.
 * Will call the destroy callback for all region IDs that were created, if a
 * destroy callback was set.
 * No open regions are allowed when this function is called, otherwise an
 * assertion will be triggered.
 */
void yac_instrument_clear_callbacks(void);

/** Human-readable name for a region ID, e.g. for logging by a tool
 *  that doesn't use create_cb. */
const char *yac_instrument_region_name(yac_instrument_region_id id);

// YAC PUBLIC HEADER STOP

#endif // INSTRUMENT_H