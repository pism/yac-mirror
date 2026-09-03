// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef YAC_PAK_CONFIG_H
#define YAC_PAK_CONFIG_H

#include <mpi.h>

/* Environment variables:
 *   YAC_PAK_TRACE=0|1            enable tracing (default: 0)
 *   YAC_PAK_TRACE_LEVEL=0|1|2    coupling trace level (default: 1);
 *                                 level 0: no coupling events (setup events
 *                                          still recorded if TRACE_SETUP=1)
 *                                 level 1: PUT/GET/AGET exchange events
 *                                 level 2: additionally the nested
 *                                          interpolation/compute regions
 *   YAC_PAK_TRACE_SETUP=0|1      also record setup-phase events (default: 0)
 *   YAC_PAK_TRACE_CAPACITY=<n>   event buffer size per rank (default: 4096)
 *                                 buffer grows automatically; aborts on OOM
 *   YAC_PAK_TRACE_DIR=<path>     output directory (default: auto-generated)
 *   YAC_PAK_TRACE_STRIDE=<n>     write only every n-th rank of each component
 *                                 (default: 1) the first rank of a component
 *                                 always writes
 *   YAC_PAK_TRACE_FLUSH_TIME=0|1 include flush_duration_s in header
 *                                 (default: 1)
 *   YAC_PAK_TRACE_CONFIG=0|1     store coupling configuration in trace
 *                                 directory at enddef (default: 0)
 *                                 (only for YAC_PAK_TRACE=1)
 *   YAC_PAK_TRACE_AUTOFLUSH=0|1  flush the trace in yac_pak_delete
 *                                 (default: 1); with 0 the caller decides
 *                                 when to call yac_pak_flush_trace
 *   YAC_PAK_TRACE_VERBOSE=0|1    print progress messages to stderr
 *                                 (default: 0)
 *   YAC_PAK_TRACE_WRITE_MODE=buffered_per_rank|unbuffered_per_rank|
 *                            buffered_per_io_rank
 *                                when and by whom event rows are written
 *                                 (default: buffered_per_rank).
 *                                 "unbuffered_per_rank" writes each row as it
 *                                 occurs and keeps a {..}.open file with the
 *                                 events currently in progress.
 *                                 "buffered_per_io_rank" buffers like
 *                                 buffered_per_rank, but redistributes the
 *                                 events onto the io ranks at the end, so
 *                                 that only those write.
 *                                 The names "at_finalize", "instant" and
 *                                 "collective" of YAC PAK 0.2.0 remain valid
 *                                 aliases of the three modes.
 *
 * Output: each rank writes {dir}/{component}_r{rank}.csv, in write mode
 *         "buffered_per_io_rank" each io rank writes {dir}/trace_io{i}.csv
 */

#define YAC_PAK_TRACE_ENV            "YAC_PAK_TRACE"
#define YAC_PAK_TRACE_LEVEL_ENV      "YAC_PAK_TRACE_LEVEL"
#define YAC_PAK_TRACE_SETUP_ENV      "YAC_PAK_TRACE_SETUP"
#define YAC_PAK_TRACE_CAPACITY_ENV   "YAC_PAK_TRACE_CAPACITY"
#define YAC_PAK_TRACE_DIR_ENV        "YAC_PAK_TRACE_DIR"
#define YAC_PAK_TRACE_STRIDE_ENV     "YAC_PAK_TRACE_STRIDE"
#define YAC_PAK_TRACE_FLUSH_TIME_ENV "YAC_PAK_TRACE_FLUSH_TIME"
#define YAC_PAK_TRACE_CONFIG_ENV     "YAC_PAK_TRACE_CONFIG"
#define YAC_PAK_TRACE_AUTOFLUSH_ENV  "YAC_PAK_TRACE_AUTOFLUSH"
#define YAC_PAK_TRACE_WRITE_MODE_ENV "YAC_PAK_TRACE_WRITE_MODE"
#define YAC_PAK_TRACE_VERBOSE_ENV    "YAC_PAK_TRACE_VERBOSE"

enum {
  YAC_PAK_TRACE_CAPACITY_DEFAULT = 4096,
  YAC_PAK_TRACE_CAPACITY_MIN     = 1,
};

/**
 * When the event rows are written, and by which ranks.
 *
 * Both aspects share one variable instead of getting one each, because they
 * are not independent: the fourth combination their names suggest,
 * "unbuffered_per_io_rank", cannot be built. The redistribution onto the io
 * ranks is collective, so doing it per event would hang on exactly the rank
 * that the unbuffered mode exists to find. That leaves the three below.
 */
typedef enum {
  //! buffered until finalisation, one file per rank
  YAC_PAK_TRACE_WRITE_BUFFERED_PER_RANK,
  //! as the events end, one file per rank
  YAC_PAK_TRACE_WRITE_UNBUFFERED_PER_RANK,
  //! buffered until finalisation, one file per io rank
  YAC_PAK_TRACE_WRITE_BUFFERED_PER_IO_RANK,
} yac_pak_trace_write_mode_t;

/**
 * Name of a write mode, as YAC_PAK_TRACE_WRITE_MODE spells it.
 *
 * \param[in] mode Write mode
 * \return Current name of `mode`, never one of its deprecated aliases;
 *         "unknown" if `mode` has no name at all
 */
char const * yac_pak_trace_write_mode_name(yac_pak_trace_write_mode_t mode);

/**
 * Read the write mode from YAC_PAK_TRACE_WRITE_MODE.
 *
 * \param[in] comm Communicator
 * \return The write mode; aborts if the variable names none
 *
 * \remark Collective on `comm`, so the mode is the same on every rank. The
 *         writers rely on that: their constructors may do collectives.
 */
yac_pak_trace_write_mode_t yac_pak_trace_write_mode_from_env(MPI_Comm comm);

/**
 * Create the trace directory named by YAC_PAK_TRACE_DIR, or an auto-generated
 * one if that variable is unset.
 *
 * Rank 0 creates the directory and broadcasts its path. An existing directory
 * is never written into; a numeric suffix is appended instead, so that an
 * earlier trace cannot be overwritten.
 *
 * \param[in] comm    Communicator
 * \param[in] rank    Rank in `comm`
 * \param[in] size    Size of `comm`, part of an auto-generated name
 * \param[in] verbose Report the directory on stderr
 * \return Path of the created directory; the caller has to free it
 *
 * \remark Collective on `comm`.
 */
char * yac_pak_config_make_trace_dir(
  MPI_Comm comm, int rank, int size, int verbose);

/**
 * Build the path of a per-rank trace file: {dir}/{comp}_r{rank}{suffix}.
 *
 * \param[in] dir    Trace directory
 * \param[in] comp   Component name
 * \param[in] rank   Rank that writes the file
 * \param[in] suffix File name suffix, e.g. ".csv"
 * \return The path; the caller has to free it
 */
char * yac_pak_output_path_per_rank(
  char const * dir, char const * comp, int rank, char const * suffix);

/**
 * Build the path of an io rank trace file: {dir}/trace_io{idx}.csv.
 *
 * Such a file holds the events of many ranks, so it carries no component
 * name (write mode "buffered_per_io_rank").
 *
 * \param[in] dir         Trace directory
 * \param[in] io_rank_idx Position of the io rank in the list of io ranks
 * \return The path; the caller has to free it
 */
char * yac_pak_output_path_io_rank(char const * dir, int io_rank_idx);

#endif // YAC_PAK_CONFIG_H
