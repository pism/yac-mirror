// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include "instrument.h"
#include "instrument_internal.h"
#include "yac_assert.h"
#include "utils_common.h"

/* Reuses the codebase's generic id<->name lookup facility (see
 * yac_name_type_pair_utils in utils_common.h; the same pattern is used e.g.
 * for yac_location in location.c) instead of a bespoke, unbounded lookup
 * table, so looking up an out-of-range id is caught below instead of
 * reading out of bounds. */
static struct yac_name_type_pair const yac_region_name_type_pair[] = {
#define X(id, str) {.name = str, .type = (int)YAC_INSTR_##id},
  YAC_INSTRUMENT_REGION_TABLE
#undef X
  {.name = "total number of instrumented regions",
   .type = (int)YAC_INSTR_REGION_COUNT}
};

#define CHECK_REGION_ID(id) \
  YAC_ASSERT_F( \
    (int)(id) >= 0 && (int)(id) < YAC_INSTR_REGION_COUNT, \
    "invalid instrumentation region id %d", (int)(id))

static char const *yac_region_name(yac_instrument_region_id id) {

  char const *name =
    yac_name_type_pair_get_name(
      yac_region_name_type_pair, YAC_INSTR_REGION_COUNT, (int)id);
  YAC_ASSERT_F(name != NULL, "invalid instrumentation region id %d", (int)id)
  return name;
}

/**
 * @brief State of a single instrumented region ID.
 *
 * This struct tracks the opaque handle returned by the create callback,
 * whether the create callback has been called for this ID, and the current
 * nesting depth of this region ID (or -1 if it is not currently active).
 */
typedef struct {
  void *handle;   /* opaque handle returned by the create callback */
  int   resolved; /* 0/1: has the create callback been called for this id */
  int   depth;    /* nesting depth at which this id is currently open, or -1 */
} yac_region_state;

/**
 * @brief Frame of an open instrumented region.
 *
 * Stack of the currently-open regions, indexed by nesting depth (the slot
 * just below yac_free_frame is the innermost). Self-nesting of the same id
 * is disallowed, so at most YAC_INSTR_REGION_COUNT regions can be open at
 * once, and this array can never overflow. Lets yac_instrument_stop_impl
 * identify the *actual* innermost open region by name/location when a stop
 * doesn't match it, instead of only reporting depth numbers. */
typedef struct {
  yac_instrument_region_id id;
  char const *file;
  int line;
} yac_region_open_frame;

static yac_region_state yac_region[YAC_INSTR_REGION_COUNT];
static yac_region_open_frame yac_region_open[YAC_INSTR_REGION_COUNT];

// Callback function pointers and user data for instrumentation.
static yac_instrument_create_cb  yac_create_cb  = NULL;
static yac_instrument_start_cb   yac_start_cb   = NULL;
static yac_instrument_stop_cb    yac_stop_cb    = NULL;
static yac_instrument_destroy_cb yac_destroy_cb = NULL;
static void                     *yac_user_data  = NULL;

/**
 * Points at the next free slot in yac_region_open, i.e. one past the
 * innermost open region. NULL means instrumentation is disabled (no
 * callbacks registered); otherwise the current nesting depth is
 * (yac_free_frame - yac_region_open), and yac_free_frame == yac_region_open
 * means active with no region currently open. */
static yac_region_open_frame *yac_free_frame = NULL;

/**
 * Helper macros for checking the instrumentation state.
 */
#define INSTR_IS_ACTIVE() (yac_free_frame != NULL)
#define INSTR_DEPTH() (int)(yac_free_frame - yac_region_open)
#define INSTR_HAS_OPEN() (yac_free_frame != yac_region_open)
#define INSTR_INNERMOST_OPEN() (yac_free_frame - 1)

static void yac_instrument_open_frame_reset(yac_region_open_frame *frame) {
  frame->id   = YAC_INSTR_REGION_COUNT;
  frame->file = NULL;
  frame->line = -1;
}

void yac_instrument_set_callbacks(yac_instrument_create_cb create_cb,
                                  yac_instrument_start_cb start_cb,
                                  yac_instrument_stop_cb stop_cb,
                                  yac_instrument_destroy_cb destroy_cb,
                                  void *user_data) {

  // Check that no regions are currently active/open, because changing the
  // callbacks while regions are active would leave the instrumentation state
  // inconsistent and could lead to memory leaks (e.g. if the destroy callback
  // is changed while regions are still active, the handles owned by the
  // previous registration would never be destroyed).
  YAC_ASSERT_F(
    !INSTR_IS_ACTIVE() || !INSTR_HAS_OPEN(),
    "Cannot change callbacks while regions are active — region '%s', "
    "started at %s:%d, was never stopped.",
    yac_region_name(INSTR_INNERMOST_OPEN()->id),
    INSTR_INNERMOST_OPEN()->file, INSTR_INNERMOST_OPEN()->line);

  // Destroy handles owned by the *previous* registration, using the
  // *previous* destroy_cb/user_data — not the ones being installed.
  if (yac_destroy_cb) {
    for (size_t i = 0; i < YAC_INSTR_REGION_COUNT; i++) {
      if (yac_region[i].resolved)
        yac_destroy_cb((int)i, yac_region[i].handle, yac_user_data);
    }
  }

  // Reset all state for the new registration.
  for (int i = 0; i < YAC_INSTR_REGION_COUNT; i++) {
    yac_region[i] =
      (yac_region_state){.handle = NULL, .resolved = 0, .depth = -1};
    yac_instrument_open_frame_reset(&yac_region_open[i]);
  }

  YAC_ASSERT(
    (start_cb || stop_cb) ||
      (!create_cb && !destroy_cb && !user_data),
    "At least one of start_cb or stop_cb must be provided, otherwise "
    "instrumentation is disabled and all other callbacks/user_data must be "
    "NULL.");

  // Set the new callbacks and user data. If no start/stop callbacks are
  // provided, disable instrumentation (yac_free_frame = NULL) to avoid
  // unnecessary work in the start/stop
  yac_free_frame = (start_cb || stop_cb) ? yac_region_open : NULL;
  yac_create_cb  = INSTR_IS_ACTIVE() ? create_cb : NULL;
  yac_start_cb   = start_cb;
  yac_stop_cb    = stop_cb;
  yac_destroy_cb = INSTR_IS_ACTIVE() ? destroy_cb : NULL;
  yac_user_data  = INSTR_IS_ACTIVE() ? user_data : NULL;
}

void yac_instrument_clear_callbacks(void) {

  yac_instrument_set_callbacks(NULL, NULL, NULL, NULL, NULL);
}

const char *yac_instrument_region_name(yac_instrument_region_id id) {

  return yac_region_name(id);
}

// Fortran-facing wrapper: takes a plain int (the C enum's interoperable
// representation), converts it to yac_instrument_region_id, and delegates
// to yac_instrument_region_name, which does the plausibility check.
const char *yac_instrument_region_name_f2c(int id) {

  YAC_ASSERT_F(
    id >= 0 && id < YAC_INSTR_REGION_COUNT,
    "invalid instrumentation region id %d", id)

  return yac_instrument_region_name((yac_instrument_region_id)id);
}

void yac_instrument_start_impl(
  yac_instrument_region_id id, char const *file, int line) {

  CHECK_REGION_ID(id);

  // Return early if instrumentation is disabled, to avoid unnecessary work
  if (!INSTR_IS_ACTIVE()) return;

  // Lazy registration: create the region handle on first entry, if a
  // create callback was provided. Otherwise, the handle remains NULL.
  if (!yac_region[id].resolved) {
    yac_region[id].handle =
      yac_create_cb ? yac_create_cb(id, yac_user_data) : NULL;
    yac_region[id].resolved = 1;
  }

  // Check for self-nesting of the same region ID: if it is still open, this
  // is either a genuine recursive re-entry, or a prior YAC_INSTRUMENT_STOP
  // for this id was skipped (e.g. by an early return) — point at where that
  // still-open region was started, so the mismatch is actionable.
  YAC_ASSERT_F(
    yac_region[id].depth == -1,
    "Region '%s' started at %s:%d while already active at depth %d "
    "(opened at %s:%d) — recursive nesting of the same region is not "
    "allowed, and a missing YAC_INSTRUMENT_STOP for the earlier call is a "
    "likely cause.",
    yac_region_name(id), file, line, yac_region[id].depth,
    yac_region_open[yac_region[id].depth].file,
    yac_region_open[yac_region[id].depth].line)

  // Update the depth of this region ID, push it onto the open-region stack,
  // and advance the free-frame pointer.
  int curr_depth = INSTR_DEPTH();
  yac_region[id].depth = curr_depth;
  *yac_free_frame =
    (yac_region_open_frame){.id = id, .file = file, .line = line};
  yac_free_frame++;

  // Call the start callback if it was provided.
  if (yac_start_cb)
    yac_start_cb(id, yac_region[id].handle, curr_depth, yac_user_data);
}

void yac_instrument_stop_impl(
  yac_instrument_region_id id, char const *file, int line) {

  CHECK_REGION_ID(id);

  // Return early if instrumentation is disabled, to avoid unnecessary work
  if (!INSTR_IS_ACTIVE()) return;

  // Check that the region is currently active (depth != -1) - if it isn't,
  // this is either a genuine stop of an inactive region, or a prior
  // YAC_INSTRUMENT_START for this id was skipped (e.g. by an early return).
  YAC_ASSERT_F(
    yac_region[id].depth != -1,
    "Region '%s' stopped at %s:%d while not active — instrumentation is "
    "corrupted.", yac_region_name(id), file, line)

  // The region being stopped must be the innermost currently-open one
  // (proper LIFO nesting). If it isn't, name the region that actually IS
  // innermost and where it was opened - a much more actionable diagnostic
  // than a bare depth mismatch, and the direct symptom of a skipped
  // YAC_INSTRUMENT_STOP for that region (e.g. by an early return).
  YAC_ASSERT_F(
    INSTR_INNERMOST_OPEN()->id == id,
    "Region '%s' stopped at %s:%d, but the innermost open region is '%s' "
    "(opened at %s:%d) — a YAC_INSTRUMENT_STOP for it was skipped.",
    yac_region_name(id), file, line,
    yac_region_name(INSTR_INNERMOST_OPEN()->id),
    INSTR_INNERMOST_OPEN()->file, INSTR_INNERMOST_OPEN()->line)

  // Pop the open-region stack and reset the depth of this region ID.
  yac_region[id].depth = -1;
  yac_instrument_open_frame_reset(INSTR_INNERMOST_OPEN());
  yac_free_frame--;

  // Call the stop callback if it was provided.
  if (yac_stop_cb)
    yac_stop_cb(id, yac_region[id].handle, INSTR_DEPTH(), yac_user_data);
}