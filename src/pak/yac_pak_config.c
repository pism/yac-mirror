// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <mpi.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "yac_pak.h"
#include "yac_pak_config.h"
#include "yac_assert.h"
#include "yac_mpi_common.h"
#include "utils_common.h"
#include "utils_core.h"

/* The names "at_finalize", "instant" and "collective" of the modes are the
 * ones YAC PAK 0.2.0 introduced them under; they stay valid. They sit behind
 * the current names, because yac_pak_trace_write_mode_name returns the first
 * name of a mode and every trace is to be labelled with the current one. */
DEF_NAME_TYPE_PAIRS(
  yac_pak_trace_write_mode_pairs,
  DEF_NAME_TYPE_PAIR(
    buffered_per_rank,    YAC_PAK_TRACE_WRITE_BUFFERED_PER_RANK),
  DEF_NAME_TYPE_PAIR(
    unbuffered_per_rank,  YAC_PAK_TRACE_WRITE_UNBUFFERED_PER_RANK),
  DEF_NAME_TYPE_PAIR(
    buffered_per_io_rank, YAC_PAK_TRACE_WRITE_BUFFERED_PER_IO_RANK),
  DEF_NAME_TYPE_PAIR(
    at_finalize,          YAC_PAK_TRACE_WRITE_BUFFERED_PER_RANK),
  DEF_NAME_TYPE_PAIR(
    instant,              YAC_PAK_TRACE_WRITE_UNBUFFERED_PER_RANK),
  DEF_NAME_TYPE_PAIR(
    collective,           YAC_PAK_TRACE_WRITE_BUFFERED_PER_IO_RANK))

char const * yac_pak_trace_write_mode_name(
  yac_pak_trace_write_mode_t mode) {

  char const * name =
    yac_name_type_pair_get_name(
      yac_pak_trace_write_mode_pairs,
      (size_t)yac_pak_trace_write_mode_pairs_size, (int)mode);
  return name ? name : "unknown";
}

yac_pak_trace_write_mode_t yac_pak_trace_write_mode_from_env(MPI_Comm comm) {

  char * str_value =
    yac_getenv_str(YAC_PAK_TRACE_WRITE_MODE_ENV, "buffered_per_rank", comm);

  int const mode =
    yac_name_type_pair_get_type(
      yac_pak_trace_write_mode_pairs,
      (size_t)yac_pak_trace_write_mode_pairs_size, str_value);

  YAC_ASSERT_F(
    mode != INT_MAX,
    "\"%s\" is not a valid value for environment variable %s "
    "(expected \"buffered_per_rank\", \"unbuffered_per_rank\" or "
    "\"buffered_per_io_rank\")",
    str_value, YAC_PAK_TRACE_WRITE_MODE_ENV);

  free(str_value);

  return (yac_pak_trace_write_mode_t)mode;
}

static int directory_exists(char const * path) {
  struct stat st;
  return (stat(path, &st) == 0 && S_ISDIR(st.st_mode));
}

static void make_trace_dir(char const * path, int verbose) {
  int const error_code = mkdir(path, 0755) ? errno : 0;
  YAC_ASSERT_F(
    !error_code, "could not create trace directory '%s': %s",
    path, strerror(error_code));
  if (verbose) fprintf(stderr, "YAC PAK trace: writing to %s/\n", path);
}

char * yac_pak_config_make_trace_dir(
  MPI_Comm comm, int rank, int size, int verbose) {

  /* one size for the directory path and for any candidate derived from it,
   * so that the truncation checks below guard the copy back */
  enum {TRACE_DIR_BUF_SIZE = 512};
  char path[TRACE_DIR_BUF_SIZE];
  path[0] = '\0';

  if (rank == 0) {
    char const * dir_env = getenv(YAC_PAK_TRACE_DIR_ENV);

    // Check if the environment variable for the trace directory is set
    if (dir_env && strlen(dir_env) > 0) {
      YAC_ASSERT_F(
        strlen(dir_env) < sizeof(path),
        "YAC_PAK_TRACE_DIR path \"%s\" exceeds maximum length of %zu",
        dir_env, sizeof(path) - 1);
      strncpy(path, dir_env, sizeof(path) - 1);
      path[sizeof(path) - 1] = '\0';
      if (directory_exists(path)) {
        fprintf(stderr,
          "WARNING: YAC trace: " YAC_PAK_TRACE_DIR_ENV "='%s' already"
          " exists; appending a numeric suffix to avoid overwriting"
          " previous traces.\n",
          path);
        int found = 0;
        for (int s = 1; s <= 99; ++s) {
          char candidate[TRACE_DIR_BUF_SIZE];
          int const n =
            snprintf(candidate, sizeof(candidate), "%s_%d", path, s);
          YAC_ASSERT_F(
            n >= 0 && (size_t)n < sizeof(candidate),
            "candidate path truncated (n=%d)", n);
          if (!directory_exists(candidate)) {
            strncpy(path, candidate, sizeof(path) - 1);
            path[sizeof(path) - 1] = '\0';
            found = 1;
            break;
          }
        }
        YAC_ASSERT_F(
          found, "could not find a unique trace directory (base: '%s')",
          dir_env);
      }

    // No environment variable set, auto-generate the trace directory name
    } else {
      /* Auto-generate: traces_YYYYMMDD_HHMMSS_N{size}_v{YAC PAK VER} */
      time_t now = time(NULL);
      struct tm const * tm_info = localtime(&now);
      YAC_ASSERT(tm_info != NULL, "localtime() failed");
      char base[256];
      size_t nbase =
        strftime(base, sizeof(base), "traces_%Y%m%d_%H%M%S", tm_info);
      YAC_ASSERT(nbase > 0, "strftime() failed");
      int npath = snprintf(path, sizeof(path), "%s_N%d_v%s",
                     base, size, YAC_PAK_VERSION_STRING);
      YAC_ASSERT_F(
        npath >= 0 && (size_t)npath < sizeof(path),
        "auto-generated path exceeds maximum length of %zu",
        sizeof(path) - 1);
    }

    // Create the trace directory
    make_trace_dir(path, verbose);
  }

  // Broadcast the trace directory path to all ranks in the communicator
  yac_mpi_call(
    MPI_Bcast(path, (int)sizeof(path), MPI_CHAR, 0, comm), comm);

  return yac_string_dup(path);
}

/**
 * Number of digits the highest index of `count` items needs.
 *
 * Every index written at this width makes the file names of a run sort in
 * index order, so that a glob (`ls`, `cat comp_r*.csv`) hands them over in
 * rank order instead of lexicographic one ("r10" before "r2").
 */
static int index_width(int count) {

  int width = 1;
  for (int highest = count - 1; highest > 9; highest /= 10) ++width;
  return width;
}

/**
 * Build {dir}/{name}{tag}{index}{suffix}, with `index` zero-padded to the
 * width of the highest one of `count` indices.
 *
 * The length is exact for an `index` below `count`; a higher one is out of
 * range and runs into the truncation check.
 */
static char * output_path(
  char const * dir, char const * name, char const * tag,
  int index, int count, char const * suffix) {

  int const width = index_width(count);
  size_t const len =
    strlen(dir) + 1 + strlen(name) + strlen(tag) + (size_t)width +
    strlen(suffix) + 1;
  char * path = xmalloc(len);
  int const n =
    snprintf(
      path, len, "%s/%s%s%0*d%s", dir, name, tag, width, index, suffix);
  YAC_ASSERT_F(
    n >= 0 && (size_t)n < len, "snprintf failed or truncated (n=%d)", n);
  return path;
}

char * yac_pak_output_path_per_rank(
  char const * dir, char const * comp, int rank, int size,
  char const * suffix) {

  return output_path(dir, comp, "_r", rank, size, suffix);
}

char * yac_pak_output_path_io_rank(
  char const * dir, int io_rank_idx, int num_io_ranks) {

  return output_path(dir, "trace", "_io", io_rank_idx, num_io_ranks, ".csv");
}
