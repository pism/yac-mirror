// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/*
 * YAC PAK - YAC Performance Analysis Kit
 * Lightweight per-rank event tracing tool
 */

#ifndef YAC_PAK_H
#define YAC_PAK_H

#include <mpi.h>
#include <stdio.h>

/**
 * \defgroup yac_pak YAC Performance Analysis Kit (YAC PAK)
 * \brief Lightweight per-rank event tracing tool
 *
 * YAC PAK provides tools for event tracing, detecting load imbalances
 * and performance analysis.
 * It supports:
 * - Per-rank event timeline recording
 * - Coupling operation tracing with metadata
 * - Setup-phase event tracking
 * - Named timer registration and reporting (TODO: expand and test)
 *
 * All interface routines take a \c struct \c yac_pak pointer as their
 * first argument.  Passing \c NULL is safe and results in a no-op.
 *
 * For usage details, see \ref yac_pak_tracing_guide "YAC PAK Tracing Guide".
 */
/** @{ */

/** YAC PAK version; independent of the YAC library version. */
#define YAC_PAK_VERSION_MAJOR  0
#define YAC_PAK_VERSION_MINOR  2
#define YAC_PAK_VERSION_PATCH  0
#define YAC_PAK_VERSION_STRING "0.2.0"

/**
 * \brief Upper bounds for the strings an event carries.
 *
 * An event stores its strings in fixed-size fields, so a string passed to
 * \ref yac_pak_trace_start_ex or \ref yac_pak_trace_record has to fit into
 * one. Both limits are the ones the layers above enforce anyway: the name
 * limit is \c YAC_MAX_CHARLEN of yac.h, which is checked there for field,
 * component and grid names, the datetime limit is \c MAX_DATETIME_STR_LEN of
 * mtime. Neither of those headers can be included here, because YAC PAK sits
 * below both, so the values are repeated.
 */
enum {
  //! longest field, component or grid name, excluding the null byte
  YAC_PAK_MAX_NAME_LEN     = 132,
  //! longest datetime string, excluding the null byte
  YAC_PAK_MAX_DATETIME_LEN = 32,
};

/** Opaque handle for a YAC PAK instance. */
struct yac_pak;

/**
 * \brief Event type for YAC PAK trace entries.
 * Defines the type of events that can be recorded in YAC PAK traces.
 */
typedef enum {
  YAC_PAK_EVENT_TYPE_INIT     = 0,
  YAC_PAK_EVENT_TYPE_DEF_COMP,
  YAC_PAK_EVENT_TYPE_SYNC_DEF,
  YAC_PAK_EVENT_TYPE_ENDDEF,
  YAC_PAK_EVENT_TYPE_FINALIZE,
  YAC_PAK_EVENT_TYPE_GET,
  YAC_PAK_EVENT_TYPE_AGET,
  YAC_PAK_EVENT_TYPE_PUT,
  YAC_PAK_EVENT_TYPE_REGION,
  YAC_PAK_EVENT_TYPE_UPDATE,
  YAC_PAK_EVENT_TYPE_WAIT,
} yac_pak_event_type_t;

/**
 * \brief YAC PAK coupling trace level.
 *
 * The value of \c YAC_PAK_TRACE_LEVEL and equivalently the category of a
 * coupling event, are gated together (event level <= setting). It is a coarse
 * level, not a nesting depth (nesting depth is separate and unbounded).
 * Setup-phase events are gated separately by \c YAC_PAK_TRACE_SETUP,
 * independent of this level (see \ref yac_pak_trace_start_ex).
 */
typedef enum {
  YAC_PAK_TRACE_LEVEL_OFF      = 0, //!< no coupling events
  YAC_PAK_TRACE_LEVEL_COUPLING = 1, //!< PUT/GET/AGET/UPDATE/WAIT events
  YAC_PAK_TRACE_LEVEL_REGIONS  = 2, //!< + nested instrumented-region events
  YAC_PAK_TRACE_LEVEL_MAX      = YAC_PAK_TRACE_LEVEL_REGIONS, //!< highest level
} yac_pak_trace_level_t;

/**
 * \brief Construct a new YAC PAK object
 *
 * Allocates and initialises the performance analysis infrastructure.
 *
 * \param[in] comm MPI communicator to use (must not be MPI_COMM_NULL)
 * \param[in] capacity Event buffer capacity (if > 0, overrides
 *                     YAC_PAK_TRACE_CAPACITY environment variable)
 * \return Pointer to the new object, or NULL if tracing is disabled
 *
 * \note This is collective on the provided communicator
 * \note Returns \c NULL unless \c YAC_PAK_TRACE=1
 */
struct yac_pak * yac_pak_new(MPI_Comm comm, int capacity);

/**
 * \brief Destroy a YAC PAK object
 *
 * Frees all allocated memory and flushes pending traces (if autoflush
 * is enabled).  Safe to call with NULL.
 *
 * \param[in] pak YAC PAK object to destroy (may be NULL)
 *
 * \note Must be called before MPI_Finalize()
 */
void yac_pak_delete(struct yac_pak * pak);

/**
 * \brief Register a named timer
 *
 * Registers a new performance timer. Must be called collectively on all ranks
 * in the same order to ensure consistent timer indices (TODO: expand and test).
 *
 * \param[in] pak  YAC PAK object (no-op if NULL)
 * \param[in] name Name of the timer (will be duplicated internally)
 * \return Timer index (>= 0) on success, -1 on error or if pak is NULL
 *
 * \note Collective operation, all ranks must call with the same name
 *       in the same order
 */
int yac_pak_register(struct yac_pak * pak, char const * name);

/**
 * \brief Start a registered timer
 *
 * Starts timing for a previously registered timer. Local operation
 * (TODO: expand and test).
 *
 * \param[in] pak YAC PAK object (no-op if NULL)
 * \param[in] idx Timer index returned by yac_pak_register()
 * \return 0 on success, -1 on error or if pak is NULL
 */
int yac_pak_start(struct yac_pak * pak, int idx);

/**
 * \brief Stop a registered timer
 *
 * Stops timing for a running timer and accumulates the elapsed time.
 * Local operation (TODO: expand and test).
 *
 * \param[in] pak YAC PAK object (no-op if NULL)
 * \param[in] idx Timer index returned by yac_pak_register()
 * \return 0 on success, -1 if timer was not running or index is invalid
 */
int yac_pak_stop(struct yac_pak * pak, int idx);

/**
 * \brief Generate collective timer report
 *
 * Computes and prints global statistics (sum, min, max, average, count)
 * for all registered timers. Output is written by rank 0 only
 * (TODO: expand and test).
 *
 * \param[in] pak YAC PAK object (no-op if NULL)
 * \param[in] out Output stream (uses stdout if NULL)
 * \return 0 on success, -1 on error or if pak is NULL
 *
 * \note Collective operation on the communicator used at construction
 */
int yac_pak_report(struct yac_pak * pak, FILE * out);

/**
 * \brief Event tracing support
 *
 * YAC PAK can record detailed per-rank event timelines for coupling operations.
 * Traces include field name, component, grid, event type, timestamps, and
 * coupling metadata.
 *
 * \par Environment Variables (all optional)
 *
 * - \c YAC_PAK_TRACE=0|1: Enable tracing (default: 0)
 * - \c YAC_PAK_TRACE_LEVEL=0|1|2: Coupling trace level (default: 1). Level 0 records no coupling events (setup-phase events are still recorded if \c YAC_PAK_TRACE_SETUP=1); level 1 records PUT/GET/AGET/UPDATE/WAIT; level 2 additionally records nested interpolation/compute regions (and any deeper nesting).
 * - \c YAC_PAK_TRACE_SETUP=0|1: Additionally record lifecycle events (INIT, DEF_COMP, SYNC_DEF, ENDDEF, FINALIZE) together with the setup-phase regions (distributed grid pair generation, process sphere part generation) (default: 0)
 * - \c YAC_PAK_TRACE_CAPACITY=\<n\>: In-memory event buffer size per rank (default: 4096). Buffer grows automatically; aborts on OOM.
 * - \c YAC_PAK_TRACE_DIR=\<path\>: Output directory (default: auto-generated as traces_YYYYMMDD_HHMMSS_N\<number_of_processes\>_v\<YAC_PAK_VERSION\>/)
 * - \c YAC_PAK_TRACE_STRIDE=\<n\>: Write only every n-th rank of each component, counted within the component (default: 1, the first rank of every component always writes)
 * - \c YAC_PAK_TRACE_FLUSH_TIME=0|1: Include flush_duration_s in trace metadata (default: 1)
 * - \c YAC_PAK_TRACE_AUTOFLUSH=0|1: Automatically flush traces at finalize (default: 1)
 * - \c YAC_PAK_TRACE_CONFIG=0|1: Store coupling configuration in trace (default: 0) (requires \c YAC_PAK_TRACE=1)
 * - \c YAC_PAK_TRACE_WRITE_MODE=buffered_per_rank|unbuffered_per_rank|buffered_per_io_rank: When the event rows are written, and by which ranks (default: `buffered_per_rank`). `unbuffered_per_rank` writes each event as it ends and lists the events in progress in `<component>_r<rank>.open`. `buffered_per_io_rank` buffers like `buffered_per_rank`, but redistributes the events onto the IO ranks at the end, so that only those write (one `trace_io<i>.csv` each). The names `at_finalize`, `instant` and `collective` these three modes were introduced under in YAC PAK 0.2.0 remain valid aliases.
 * - \c YAC_PAK_TRACE_VERBOSE=0|1: Print progress messages (trace directory, files written) to stderr (default: 0)
 *
 * \par Output Format
 *
 * Each rank writes a CSV file: `<dir>/<component>_r<rank>.csv`, in write mode
 * `buffered_per_io_rank` each IO rank writes a `<dir>/trace_io<i>.csv` holding
 * the events of many ranks.
 *
 * Rank 0 additionally writes `trace_metadata.json` with run-level information.
 */

/**
 * \brief Query tracing status
 *
 * Checks whether event tracing is currently enabled.
 *
 * \param[in] pak YAC PAK object (returns 0 if NULL)
 * \return Non-zero if tracing is enabled, 0 otherwise
 */
int yac_pak_trace_is_enabled(struct yac_pak const * pak);

/**
 * \brief Check whether setup-phase tracing is active.
 *
 * Returns non-zero only when both the main trace flag
 * (\c YAC_PAK_TRACE=1) and the setup flag
 * (\c YAC_PAK_TRACE_SETUP=1) are set.  Use this as the guard
 * for level-0 (setup-phase) trace calls such as those in
 * \c yac_cinit, \c yac_cdef_comp, \c yac_csync_def,
 * \c yac_cenddef, and \c yac_cfinalize.
 *
 * \param[in] pak YAC PAK object (returns 0 if NULL)
 * \return Non-zero if setup-phase tracing is enabled, 0 otherwise
 */
int yac_pak_setup_trace_is_enabled(struct yac_pak const * pak);

/**
 * \brief Stop a trace event
 *
 * Stops a trace event previously started with yac_pak_trace_start_ex().
 * Records the end timestamp and stores the complete entry in the trace
 * buffer.
 *
 * \param[in] pak    YAC PAK object (no-op if NULL)
 * \param[in] handle Event handle returned by yac_pak_trace_start_ex()
 * \return 0 on success, -1 if handle is invalid or tracing is disabled
 */
int yac_pak_trace_stop(struct yac_pak * pak, int handle);

/**
 * \brief Flush trace data to disk
 *
 * Writes accumulated trace events to CSV files in the configured output
 * directory. Each rank that passes the stride gate writes its own file
 * independently (not collective).
 * Rank 0 always writes and additionally generates `trace_metadata.json`.
 *
 * In write mode `buffered_per_io_rank` the events are instead redistributed
 * onto the IO ranks and only those write, which makes this routine collective
 * on the communicator given to \ref yac_pak_new. It then has to be called by
 * every rank, also by those that recorded no event.
 *
 * After flushing, the local event buffer is cleared and can be reused.
 *
 * \param[in] pak YAC PAK object (no-op if NULL)
 * \return 0 on success, -1 if tracing was never initialized
 *
 * \note Rank 0 writes additional metadata file
 * \note Collective in write mode `buffered_per_io_rank`, independent
 *       otherwise
 */
int yac_pak_flush_trace(struct yac_pak * pak);

/**
 * \brief Start a trace event with full metadata
 *
 * Records the start of a coupling or setup event with detailed metadata.
 * Returns a handle for later use with yac_pak_trace_stop().
 *
 * \param[in] pak       YAC PAK object (returns -1 if NULL)
 * \param[in] field     Name of the field being communicated (may be NULL,
 *                      at most \ref YAC_PAK_MAX_NAME_LEN characters)
 * \param[in] component Component name (may be NULL, at most
 *                      \ref YAC_PAK_MAX_NAME_LEN characters)
 * \param[in] grid      Grid name (may be NULL, at most
 *                      \ref YAC_PAK_MAX_NAME_LEN characters)
 * \param[in] type      Event type ("PUT", "GET", "AGET", "UPDATE", "WAIT",
 *                      "REGION", "INIT", "DEF_COMP", "SYNC_DEF", "ENDDEF",
 *                      "FINALIZE")
 * \param[in] put_idx   Per-put index for source operations (-1 for GET or
 *                      aggregated PUT; TODO: implement when needed)
 * \param[in] datetime  ISO 8601 datetime string of the coupling step
 *                      (may be NULL, at most
 *                      \ref YAC_PAK_MAX_DATETIME_LEN characters). For WAIT
 *                      this is the step of the exchange being completed,
 *                      not the current one.
 * \param[in] action    Coupling action as integer (0=NONE, 1=REDUCTION,
 *                      2=COUPLING, 3=RESTART, -1=unknown)
 * \param[in] level     Coupling level of the event (see \ref
 *                      yac_pak_trace_level_t), recorded when
 *                      \p level <= YAC_PAK_TRACE_LEVEL. Ignored for
 *                      setup-phase event types (INIT, DEF_COMP, SYNC_DEF,
 *                      ENDDEF, FINALIZE; gated by YAC_PAK_TRACE_SETUP).
 * \return Event handle (>= 0) on success, -1 if disabled or on error
 *
 * \note A string longer than its limit aborts the run. The MCI checks the
 *       same limits before it gets here, so this can only be reached by
 *       calling YAC PAK directly.
 * \note Setup traces require YAC_PAK_TRACE=1 and YAC_PAK_TRACE_SETUP=1
 * \note Coupling traces require YAC_PAK_TRACE=1 and
 *       \p level <= YAC_PAK_TRACE_LEVEL; setting YAC_PAK_TRACE_LEVEL=2
 *       records level-2 (nested) events in addition to level-1 events.
 */
int yac_pak_trace_start_ex(struct yac_pak * pak,
                           char const * field,
                           char const * component,
                           char const * grid,
                           yac_pak_event_type_t type,
                           int put_idx,
                           char const * datetime,
                           int action,
                           yac_pak_trace_level_t level);

/**
 * \brief Check whether region events at a given trace level will be recorded.
 *
 * Lets callers skip setting up region instrumentation when the resulting
 * events would be discarded anyway.
 *
 * \param[in] pak   YAC PAK object (returns 0 if NULL)
 * \param[in] level Event category (see \ref yac_pak_trace_level_t), e.g.
 *                  \ref YAC_PAK_TRACE_LEVEL_REGIONS
 * \return Non-zero if a \ref yac_pak_trace_start_ex call with the same
 *         \p level would be recorded, 0 otherwise
 */
int yac_pak_region_trace_is_enabled(
  struct yac_pak const * pak, yac_pak_trace_level_t level);

/**
 * \brief Setup-phase event tracing
 *
 * Setup-phase tracing records YAC lifecycle events: INIT, DEF_COMP,
 * SYNC_DEF, ENDDEF, FINALIZE. Controlled by the YAC_PAK_TRACE_SETUP
 * environment variable.
 *
 * Setup traces:
 * - Require YAC_PAK_TRACE=1
 * - Are activated when YAC_PAK_TRACE_SETUP=1
 * - Use level=0 in yac_pak_trace_start_ex()
 */

/**
 * \brief Start a setup-phase trace event
 *
 * Convenience wrapper around yac_pak_trace_start_ex() for setup-phase
 * events (level=0). Setup events carry no field, grid, component,
 * put_idx, or datetime; this function fills those with the appropriate
 * NULL/\c -1 defaults so callers need not repeat them.
 *
 * \param[in] pak   YAC PAK object (returns -1 if NULL)
 * \param[in] name  Operation name (e.g. \c "yac_enddef"), at most
 *                   \ref YAC_PAK_MAX_NAME_LEN characters
 * \param[in] type  Event type (e.g. \c YAC_PAK_EVENT_TYPE_ENDDEF)
 * \return Event handle (>=0) on success, -1 if disabled or on error
 *
 * \note No-op unless both \c YAC_PAK_TRACE=1 and
 *       \c YAC_PAK_TRACE_SETUP=1 are set.
 */
int yac_pak_trace_start_setup(struct yac_pak * pak,
                              char const * name, yac_pak_event_type_t type);

/**
 * \brief Record a complete trace entry with explicit timestamps
 *
 * Records a trace event with pre-determined start and end times. Useful
 * for tracing operations where timing needs to be captured before the
 * YAC PAK object's trace buffers are fully set up (INIT event).
 *
 * \param[in] pak       YAC PAK object (no-op if NULL)
 * \param[in] field     Name of the field or operation (may be NULL, at most
 *                      \ref YAC_PAK_MAX_NAME_LEN characters)
 * \param[in] component Component name (may be NULL, at most
 *                      \ref YAC_PAK_MAX_NAME_LEN characters)
 * \param[in] grid      Grid name (may be NULL, at most
 *                      \ref YAC_PAK_MAX_NAME_LEN characters)
 * \param[in] type      Event type (e.g. \c YAC_PAK_EVENT_TYPE_INIT)
 * \param[in] tstart    Start timestamp (MPI_Wtime())
 * \param[in] tend      End timestamp (MPI_Wtime())
 * \return 0 on success, -1 if tracing is not enabled or on error
 *
 * \note No-op if tracing (setup or coupling) is not enabled
 * \note A string longer than its limit aborts the run
 */
int yac_pak_trace_record(struct yac_pak * pak,
                         char const * field, char const * component,
                         char const * grid, yac_pak_event_type_t type,
                         double tstart, double tend);

/**
 * \brief Return the coupling configuration output file path if enabled.
 *
 * Return coupling configuration file output path when \c YAC_PAK_TRACE=1 and
 * \c YAC_PAK_TRACE_CONFIG=1 are both set. Otherwise NULL is returned.
 * The returned string is owned by the YAC PAK object and must not be freed
 * by the caller.
 *
 * \param[in] pak YAC PAK object (returns NULL if NULL)
 * \return Path string if config output is enabled, NULL otherwise
 */
char const * yac_pak_get_config_output_path(struct yac_pak const * pak);

/**
 * \brief Set the component this process belongs to
 *
 * Called once the components are known. Name, rank and size are set together,
 * so that the trace file name and \c YAC_PAK_TRACE_STRIDE always refer to the
 * same component. May be called only once and has to be called before any
 * traced event that carries a component name.
 *
 * Without this call the component name is taken from the first traced event
 * that carries one (\c yac_pak_unknown if there is none) and the stride is
 * applied within the communicator.
 *
 * \param[in] pak       YAC PAK object (no-op if NULL)
 * \param[in] comp_name Name of the component (non-empty)
 * \param[in] comp_rank Rank within the component
 * \param[in] comp_size Number of ranks of the component
 *
 * \note Local operation
 */
void yac_pak_set_component(
  struct yac_pak * pak, char const * comp_name,
  int comp_rank, int comp_size);

/** @} */  /* end of yac_pak group */

#endif /* YAC_PAK_H */
