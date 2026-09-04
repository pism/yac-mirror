// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef YAC_PAK_CONFIG_H
#define YAC_PAK_CONFIG_H

#include <mpi.h>

/* The names of every environment variable YAC PAK reads. What each one means
 * and what it defaults to is documented for users in doc/src/tracing.dox
 * ("YAC PAK Tracing Guide"); the defaults themselves sit at the calls that
 * read them, or in the enum below, so that they cannot drift from the code.
 *
 * All of them are read collectively, so every rank sees the same value. That
 * is what lets a writer do collectives in its constructor. */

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
 * \return Path of the created directory, never NULL; the caller has to
 *         free it
 *
 * \remark Collective on `comm`.
 */
char * yac_pak_config_make_trace_dir(
  MPI_Comm comm, int rank, int size, int verbose);

/**
 * Build the path of a per-rank trace file: {dir}/{comp}_r{rank}{suffix}.
 *
 * The rank is zero-padded to the width of the highest rank of the run, so
 * that the file names of all ranks sort in rank order.
 *
 * \param[in] dir    Trace directory
 * \param[in] comp   Component name
 * \param[in] rank   Rank that writes the file
 * \param[in] size   Number of ranks of the run (sets the padding width)
 * \param[in] suffix File name suffix, e.g. ".csv"
 * \return The path; the caller has to free it
 */
char * yac_pak_output_path_per_rank(
  char const * dir, char const * comp, int rank, int size,
  char const * suffix);

/**
 * Build the path of an io rank trace file: {dir}/trace_io{idx}.csv.
 *
 * Such a file holds the events of many ranks, so it carries no component
 * name (write mode "buffered_per_io_rank"). The index is zero-padded as in
 * yac_pak_output_path_per_rank.
 *
 * \param[in] dir           Trace directory
 * \param[in] io_rank_idx   Position of the io rank in the list of io ranks
 * \param[in] num_io_ranks  Number of io ranks (sets the padding width)
 * \return The path; the caller has to free it
 */
char * yac_pak_output_path_io_rank(
  char const * dir, int io_rank_idx, int num_io_ranks);

#endif // YAC_PAK_CONFIG_H
