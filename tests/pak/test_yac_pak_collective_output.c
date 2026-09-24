// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <errno.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <mpi.h>

#include "io_utils.h"

#include "tests.h"
#include "yac_assert.h"
#include "yac_pak_file.h"
#include "test_common.h"
#include "yac_pak.h"
#include "test_yac_pak_common.h"

/** \file test_yac_pak_collective_output.c
 *  \test
 * Tests for the collective trace output of YAC PAK
 * (YAC_PAK_TRACE_WRITE_MODE=buffered_per_io_rank). Must be run with 4 MPI
 * ranks.
 *
 * The redistribution that the write mode is built on is tested in
 * test_block_redist.c, hence the tests below start at the trace files.
 *
 * Tests:
 * 1. All events end up in the files of the io ranks, in rank order, and no
 *    per-rank file is written.
 * 2. Two io ranks: the events are split as the block partition predicts.
 * 3. trace_metadata.json reports the collective write mode and its timings.
 * 4. A trace without any event writes no file and does not deadlock.
 * 5. YAC_PAK_TRACE_STRIDE: only the selected ranks contribute.
 * 6. A second flush without new events keeps the file and the metadata
 *    of the first one.
 * 7. YAC_PAK_TRACE_FLUSH_TIME=0 drops the timings but not the trace.
 * 8. More io ranks than events: only the io ranks that received events
 *    write, an empty slice leaves no file behind.
 * 9. YAC_PAK_TRACE_AUTOFLUSH=0: yac_pak_delete writes nothing and does not
 *    hang, an explicit flush still writes.
 * 10. The name "collective" of YAC PAK 0.2.0 still selects the mode.
 * 11. A flush that leaves an io rank empty removes the file it wrote in an
 *     earlier one.
 * 12. YAC_PAK_TRACE_VERBOSE=1 prints the progress messages to stderr
 *     (both with events and without).
 */

#define NUM_RANKS (4)

/* By default only one rank per node does io, which on a single node would
   reduce any rank list to its first entry. Lifting that limit to the size of
   the run pins the io ranks to the given list. */
static void utest_set_io_ranks(char const * rank_list) {
  setenv("YAC_IO_RANK_LIST", rank_list, 1);
  setenv("YAC_IO_MAX_NUM_RANKS_PER_NODE", "4", 1);
}

/* Bounds of the slice of an io rank. The convention of the block partition
   is spelled out here rather than taken from block_partition.h, so that the
   expectation stays independent of what the redistribution uses. */
static size_t utest_expected_io_start(
  size_t global_count, int io_rank_idx, int num_io_ranks) {
  return (global_count * (size_t)io_rank_idx) / (size_t)num_io_ranks;
}

/** Number of events the io rank with the given index receives. */
static size_t utest_expected_io_count(
  size_t global_count, int io_rank_idx, int num_io_ranks) {
  return
    utest_expected_io_start(global_count, io_rank_idx + 1, num_io_ranks) -
    utest_expected_io_start(global_count, io_rank_idx, num_io_ranks);
}

/** Read the rank column of every data row of a trace file. */
static int utest_read_ranks(char const * path, int * ranks, int max_ranks) {
  FILE * f = fopen(path, "r");
  if (!f) return -1;
  int header_seen = 0, count = 0;
  char line[2048];
  while (fgets(line, sizeof(line), f)) {
    if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') continue;
    if (!header_seen) { header_seen = 1; continue; }
    if (count >= max_ranks) { count = -1; break; }
    ranks[count++] = atoi(line);
  }
  yac_pak_file_close(f, path);
  return count;
}

/** Number of "# rank_meta" lines of a trace file. */
static int utest_count_rank_meta(char const * path) {
  FILE * f = fopen(path, "r");
  if (!f) return -1;
  int count = 0;
  char line[2048];
  while (fgets(line, sizeof(line), f)) {
    if (line[0] != '#') break;
    if (strncmp(line, "# rank_meta ", 12) == 0) count++;
  }
  yac_pak_file_close(f, path);
  return count;
}

/** Record n events on the local rank. */
/* `selected` is whether YAC_PAK_TRACE_STRIDE is expected to take the events
   of this rank: once the component is set the stride is final, so a rank it
   drops refuses them, and only the cases that set a stride expect that. */
static void utest_record_events(struct yac_pak * pak, int n, int selected) {
  for (int i = 0; i < n; ++i) {
    int const h =
      yac_pak_trace_start_ex(
        pak, "field_a", "tcomp", "tgrid", YAC_PAK_EVENT_TYPE_PUT, -1,
        "2026-04-20T14:30:22", YAC_PAK_ACTION_COUPLING,
        YAC_PAK_TRACE_LEVEL_COUPLING);
    if ((h >= 0) != selected) { INC_ERR; continue; }
    if ((h >= 0) && (yac_pak_trace_stop(pak, h) != 0)) INC_ERR;
  }
}

static void utest_cleanup(char const * dir, int rank) {
  utest_clear_trace_env();
  utest_clear_yac_io_env();
  if ((rank == 0) && yac_file_exists(dir)) yac_remove_directory(dir);
  MPI_Barrier(MPI_COMM_WORLD);
}

/* Test 1: one io rank collects the events of all ranks */
static void utest_collective_basic(int rank) {
  char const * dir = "collective_basic_traces";
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_WRITE_MODE", "buffered_per_io_rank", 1);
  setenv("YAC_PAK_TRACE_DIR", dir, 1);
  utest_set_io_ranks("0");

  struct yac_pak * pak = yac_pak_new(MPI_COMM_WORLD, 64);

  yac_pak_set_component(pak, "tcomp", rank, 4);
  utest_record_events(pak, rank + 1, 1);
  yac_pak_delete(pak);
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    int const total = NUM_RANKS * (NUM_RANKS + 1) / 2;
    int ranks[NUM_RANKS * (NUM_RANKS + 1) / 2];
    int const n =
      utest_read_ranks("collective_basic_traces/trace_io0.csv", ranks, total);

    if (n != total) {
      PUT_ERR_F("  FAIL: collective: %d of %d row(s) written", n, total);
    } else {
      /* the global array is ordered by rank */
      for (int i = 0, expected_rank = 0, left = 1; i < total; ++i, --left) {
        while (left == 0) { ++expected_rank; left = expected_rank + 1; }
        if (ranks[i] != expected_rank)
          PUT_ERR("  FAIL: collective: rows are not ordered by rank");
      }
    }

    if (utest_count_rank_meta("collective_basic_traces/trace_io0.csv") !=
        NUM_RANKS)
      PUT_ERR("  FAIL: collective: missing rank_meta line(s)");
    if (!utest_file_contains(
          "collective_basic_traces/trace_io0.csv",
          "# write_mode=buffered_per_io_rank"))
      PUT_ERR("  FAIL: collective: write mode missing from the header");
    if (yac_file_exists("collective_basic_traces/tcomp_r0.csv"))
      PUT_ERR("  FAIL: collective: a per-rank file was written");
  }

  utest_cleanup(dir, rank);
}

/* Test 2: two io ranks split the events as the assignment formula predicts */
static void utest_collective_multi_io(int rank) {
  char const * dir = "collective_multi_traces";
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_WRITE_MODE", "buffered_per_io_rank", 1);
  setenv("YAC_PAK_TRACE_DIR", dir, 1);
  utest_set_io_ranks("1,3");

  struct yac_pak * pak = yac_pak_new(MPI_COMM_WORLD, 64);

  yac_pak_set_component(pak, "tcomp", rank, 4);
  utest_record_events(pak, rank + 1, 1);
  yac_pak_delete(pak);
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    size_t const total = NUM_RANKS * (NUM_RANKS + 1) / 2;
    /* counts 1,2,3,4 over two io ranks: rows 0-4 and rows 5-9 */
    int const ref_ranks[2][5] = {{0, 1, 1, 2, 2}, {2, 3, 3, 3, 3}};
    int const ref_num_rank_meta[2] = {3, 2};

    for (int k = 0; k < 2; ++k) {
      char path[128];
      snprintf(path, sizeof(path), "%s/trace_io%d.csv", dir, k);
      int ranks[16];
      int const n = utest_read_ranks(path, ranks, 16);
      int const expected = (int)utest_expected_io_count(total, k, 2);
      if (n != expected) {
        PUT_ERR_F(
          "  FAIL: collective: io rank %d wrote %d of %d row(s)",
          k, n, expected);
        continue;
      }
      for (int i = 0; i < n; ++i)
        if (ranks[i] != ref_ranks[k][i])
          PUT_ERR("  FAIL: collective: wrong rank in a slice");
      if (utest_count_rank_meta(path) != ref_num_rank_meta[k])
        PUT_ERR("  FAIL: collective: wrong number of rank_meta lines");
    }
  }

  utest_cleanup(dir, rank);
}

/* Test 3: trace_metadata.json describes the collective flush */
static void utest_collective_metadata(int rank) {
  char const * dir = "collective_meta_traces";
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_WRITE_MODE", "buffered_per_io_rank", 1);
  setenv("YAC_PAK_TRACE_DIR", dir, 1);
  utest_set_io_ranks("0,2");

  struct yac_pak * pak = yac_pak_new(MPI_COMM_WORLD, 64);

  yac_pak_set_component(pak, "tcomp", rank, 4);
  utest_record_events(pak, 2, 1);
  yac_pak_delete(pak);
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    char const * path = "collective_meta_traces/trace_metadata.json";
    char const * keys[] = {
      "\"write_mode\": \"buffered_per_io_rank\"", "\"num_io_ranks\": 2",
      "\"num_events\": 8", "\"bytes_per_event\"", "\"sync_max_s\"",
      "\"exchange_max_s\"", "\"render_max_s\"", "\"write_max_s\"",
      "\"max_events_per_io_rank\""};
    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); ++i)
      if (!utest_file_contains(path, keys[i]))
        PUT_ERR_F("  FAIL: collective: %s missing from the metadata", keys[i]);
  }

  utest_cleanup(dir, rank);
}

/* Test 4: a trace without any event writes no file */
static void utest_collective_empty(int rank) {
  char const * dir = "collective_empty_traces";
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_WRITE_MODE", "buffered_per_io_rank", 1);
  setenv("YAC_PAK_TRACE_DIR", dir, 1);
  utest_set_io_ranks("0");

  struct yac_pak * pak = yac_pak_new(MPI_COMM_WORLD, 64);

  yac_pak_set_component(pak, "tcomp", rank, 4);
  yac_pak_delete(pak);
  MPI_Barrier(MPI_COMM_WORLD);

  if ((rank == 0) && yac_file_exists("collective_empty_traces/trace_io0.csv"))
    PUT_ERR("  FAIL: collective: a file was written for an empty trace");

  utest_cleanup(dir, rank);
}

/* Test 5: the stride selects the contributing ranks */
static void utest_collective_stride(int rank) {
  char const * dir = "collective_stride_traces";
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_WRITE_MODE", "buffered_per_io_rank", 1);
  setenv("YAC_PAK_TRACE_STRIDE", "2", 1);
  setenv("YAC_PAK_TRACE_DIR", dir, 1);
  utest_set_io_ranks("0");

  struct yac_pak * pak = yac_pak_new(MPI_COMM_WORLD, 64);

  yac_pak_set_component(pak, "tcomp", rank, 4);
  utest_record_events(pak, 3, (rank % 2) == 0);
  yac_pak_delete(pak);
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    int ranks[32];
    int const n =
      utest_read_ranks("collective_stride_traces/trace_io0.csv", ranks, 32);
    /* ranks 0 and 2 pass the stride, three events each */
    if (n != 6) {
      PUT_ERR_F("  FAIL: collective: stride yielded %d of 6 row(s)", n);
    } else {
      for (int i = 0; i < n; ++i)
        if (ranks[i] != ((i < 3) ? 0 : 2))
          PUT_ERR("  FAIL: collective: a skipped rank contributed events");
    }
  }

  utest_cleanup(dir, rank);
}

/* Test 6: the flush at finalisation must not discard an explicit one */
static void utest_collective_repeated_flush(int rank) {
  char const * dir = "collective_reflush_traces";
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_WRITE_MODE", "buffered_per_io_rank", 1);
  setenv("YAC_PAK_TRACE_DIR", dir, 1);
  utest_set_io_ranks("0");

  struct yac_pak * pak = yac_pak_new(MPI_COMM_WORLD, 64);

  yac_pak_set_component(pak, "tcomp", rank, 4);
  utest_record_events(pak, 2, 1);
  if (yac_pak_flush_trace(pak) != 0) INC_ERR;
  /* no further events: the flush in yac_pak_delete has nothing to write */
  yac_pak_delete(pak);
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    int ranks[32];
    int const n =
      utest_read_ranks("collective_reflush_traces/trace_io0.csv", ranks, 32);
    if (n != 2 * NUM_RANKS)
      PUT_ERR_F(
        "  FAIL: collective: %d of %d row(s) survived the second flush",
        n, 2 * NUM_RANKS);

    /* the metadata has to describe the flush that wrote the file, not the
       empty one that followed it */
    char const * path = "collective_reflush_traces/trace_metadata.json";
    char key[64];
    snprintf(key, sizeof(key), "\"num_events\": %d", 2 * NUM_RANKS);
    if (!utest_file_contains(path, key))
      PUT_ERR_F(
        "  FAIL: collective: the second flush overwrote %s", key);
    snprintf(
      key, sizeof(key), "\"max_events_per_io_rank\": %d", 2 * NUM_RANKS);
    if (!utest_file_contains(path, key))
      PUT_ERR_F(
        "  FAIL: collective: the second flush overwrote %s", key);
  }

  utest_cleanup(dir, rank);
}

/* Test 7: YAC_PAK_TRACE_FLUSH_TIME=0 skips the timings, not the trace */
static void utest_collective_no_flush_time(int rank) {
  char const * dir = "collective_notime_traces";
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_WRITE_MODE", "buffered_per_io_rank", 1);
  setenv("YAC_PAK_TRACE_FLUSH_TIME", "0", 1);
  setenv("YAC_PAK_TRACE_DIR", dir, 1);
  utest_set_io_ranks("0");

  struct yac_pak * pak = yac_pak_new(MPI_COMM_WORLD, 64);

  yac_pak_set_component(pak, "tcomp", rank, 4);
  utest_record_events(pak, 2, 1);
  yac_pak_delete(pak);
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    int ranks[32];
    int const n =
      utest_read_ranks("collective_notime_traces/trace_io0.csv", ranks, 32);
    if (n != 2 * NUM_RANKS)
      PUT_ERR_F(
        "  FAIL: collective: %d of %d row(s) written without flush timing",
        n, 2 * NUM_RANKS);
    if (utest_file_contains(
          "collective_notime_traces/trace_io0.csv", "# flush_duration_s"))
      PUT_ERR("  FAIL: collective: flush duration in the header");

    char const * path = "collective_notime_traces/trace_metadata.json";
    /* the sizes do not come from the reduction and are still reported */
    if (!utest_file_contains(path, "\"num_events\": 8"))
      PUT_ERR("  FAIL: collective: num_events missing from the metadata");
    if (utest_file_contains(path, "\"flush\""))
      PUT_ERR("  FAIL: collective: flush block in the metadata");
  }

  utest_cleanup(dir, rank);
}

/* Test 8: more io ranks than events leaves no file for the empty slices */
static void utest_collective_empty_slices(int rank) {
  char const * dir = "collective_slices_traces";
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_WRITE_MODE", "buffered_per_io_rank", 1);
  setenv("YAC_PAK_TRACE_DIR", dir, 1);
  utest_set_io_ranks("0,1,2,3");

  struct yac_pak * pak = yac_pak_new(MPI_COMM_WORLD, 64);

  yac_pak_set_component(pak, "tcomp", rank, 4);
  /* one event for four io ranks: it goes to the single slice that the
     partition does not leave empty */
  if (rank == 0) utest_record_events(pak, 1, 1);
  yac_pak_delete(pak);
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    for (int k = 0; k < NUM_RANKS; ++k) {
      char path[128];
      snprintf(path, sizeof(path), "%s/trace_io%d.csv", dir, k);
      int const expected = (int)utest_expected_io_count(1, k, NUM_RANKS);

      /* a file of nothing but a header would say nothing a reader needs */
      if (expected == 0) {
        if (yac_file_exists(path))
          PUT_ERR_F("  FAIL: collective: %s holds no event", path);
        continue;
      }

      if (!yac_file_exists(path)) {
        PUT_ERR_F("  FAIL: collective: %s is missing", path);
        continue;
      }
      int ranks[8];
      if (utest_read_ranks(path, ranks, 8) != expected)
        PUT_ERR_F(
          "  FAIL: collective: %s does not hold %d row(s)", path, expected);
      if (utest_count_rank_meta(path) != expected)
        PUT_ERR_F(
          "  FAIL: collective: %s does not hold %d rank_meta line(s)",
          path, expected);
    }
  }

  utest_cleanup(dir, rank);
}

/* Test 9: YAC_PAK_TRACE_AUTOFLUSH=0 leaves the writing to the caller.
   The two halves need their own directory each, because yac_pak_new gives
   an existing YAC_PAK_TRACE_DIR a numeric suffix rather than reusing it. */
static void utest_collective_no_autoflush(int rank) {
  char const * dir_auto = "collective_noflush_traces";
  char const * dir_explicit = "collective_reflush2_traces";
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_WRITE_MODE", "buffered_per_io_rank", 1);
  setenv("YAC_PAK_TRACE_AUTOFLUSH", "0", 1);
  setenv("YAC_PAK_TRACE_DIR", dir_auto, 1);
  utest_set_io_ranks("0");

  /* without a flush of its own, yac_pak_delete must write nothing and,
     because it does not enter the collective flush, must not hang either */
  struct yac_pak * pak = yac_pak_new(MPI_COMM_WORLD, 64);
  yac_pak_set_component(pak, "tcomp", rank, 4);
  utest_record_events(pak, 2, 1);
  yac_pak_delete(pak);
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    /* the directory is there either way, so the two checks below are about
       the files in it and not about a directory that was never created */
    if (!yac_file_exists(dir_auto))
      PUT_ERR("  FAIL: collective: no trace directory was created");
    if (yac_file_exists("collective_noflush_traces/trace_io0.csv"))
      PUT_ERR("  FAIL: collective: autoflush=0 but a trace file was written");
    if (yac_file_exists("collective_noflush_traces/trace_metadata.json"))
      PUT_ERR("  FAIL: collective: autoflush=0 but metadata was written");
    if (yac_file_exists(dir_auto)) yac_remove_directory(dir_auto);
  }
  MPI_Barrier(MPI_COMM_WORLD);

  /* an explicit flush still writes, and the delete that follows does not
     undo it */
  setenv("YAC_PAK_TRACE_DIR", dir_explicit, 1);
  pak = yac_pak_new(MPI_COMM_WORLD, 64);
  yac_pak_set_component(pak, "tcomp", rank, 4);
  utest_record_events(pak, 2, 1);
  if (yac_pak_flush_trace(pak) != 0) INC_ERR;
  yac_pak_delete(pak);
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    int ranks[32];
    int const n =
      utest_read_ranks("collective_reflush2_traces/trace_io0.csv", ranks, 32);
    if (n != 2 * NUM_RANKS)
      PUT_ERR_F(
        "  FAIL: collective: explicit flush wrote %d of %d row(s)",
        n, 2 * NUM_RANKS);
  }

  utest_cleanup(dir_explicit, rank);
}


/* Test 10: "collective", the name this mode was introduced under, still
             selects it, and the trace carries the current name */
static void utest_collective_alias(int rank) {
  char const * dir = "collective_alias_traces";
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_WRITE_MODE", "collective", 1);
  setenv("YAC_PAK_TRACE_DIR", dir, 1);
  utest_set_io_ranks("0");

  struct yac_pak * pak = yac_pak_new(MPI_COMM_WORLD, 64);

  yac_pak_set_component(pak, "tcomp", rank, 4);
  utest_record_events(pak, 1, 1);
  yac_pak_delete(pak);
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    char const * csv = "collective_alias_traces/trace_io0.csv";
    /* one file holding every rank instead of one file per rank is what the
     * mode is, so it shows that the alias selected this one and not another */
    if (utest_count_rank_meta(csv) != NUM_RANKS)
      PUT_ERR("  FAIL: alias: no io rank file holding every rank");
    if (!utest_file_contains(csv, "# write_mode=buffered_per_io_rank"))
      PUT_ERR("  FAIL: alias: trace not labelled with the current name");
  }

  utest_cleanup(dir, rank);
}

/* Test 11: a flush replaces what an earlier one wrote, so an io rank that
             this flush leaves empty must not keep the file of the last */
static void utest_collective_stale_file(int rank) {
  char const * dir = "collective_stale_traces";
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_WRITE_MODE", "buffered_per_io_rank", 1);
  setenv("YAC_PAK_TRACE_DIR", dir, 1);
  utest_set_io_ranks("0,1,2,3");

  struct yac_pak * pak = yac_pak_new(MPI_COMM_WORLD, 64);

  yac_pak_set_component(pak, "tcomp", rank, 4);

  /* one event per rank over four io ranks: every io rank writes a file */
  utest_record_events(pak, 1, 1);
  if (yac_pak_flush_trace(pak) != 0) INC_ERR;
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0)
    for (int k = 0; k < NUM_RANKS; ++k) {
      char path[128];
      snprintf(path, sizeof(path), "%s/trace_io%d.csv", dir, k);
      if (!yac_file_exists(path))
        PUT_ERR_F("  FAIL: collective: %s of the first flush is missing", path);
    }
  MPI_Barrier(MPI_COMM_WORLD);

  /* a single event in the second flush leaves three of the four empty */
  if (rank == 0) utest_record_events(pak, 1, 1);
  yac_pak_delete(pak);
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0)
    for (int k = 0; k < NUM_RANKS; ++k) {
      char path[128];
      snprintf(path, sizeof(path), "%s/trace_io%d.csv", dir, k);
      int const expected = (int)utest_expected_io_count(1, k, NUM_RANKS);
      if ((expected == 0) && yac_file_exists(path))
        PUT_ERR_F(
          "  FAIL: collective: %s still holds the events of an earlier flush",
          path);
      if ((expected > 0) && !yac_file_exists(path))
        PUT_ERR_F("  FAIL: collective: %s is missing", path);
    }

  utest_cleanup(dir, rank);
}

static int utest_capture_stderr(
  char const * path, int rank, int * saved_fd) {
  *saved_fd = -1;
  if (rank != 0) return 0;
  yac_pak_file_flush(stderr, "stderr");
  *saved_fd = dup(fileno(stderr));
  int const dup_error = (*saved_fd < 0) ? errno : 0;
  YAC_ASSERT_F(
    *saved_fd >= 0, "could not duplicate stderr: %s",
    strerror(dup_error));
  if (!freopen(path, "w", stderr)) {
    PUT_ERR("  FAIL: verbose: could not redirect stderr");
    return -1;
  }
  return 0;
}

static void utest_restore_stderr(int saved_fd) {
  yac_pak_file_flush(stderr, "stderr");
  int const dup2_error =
    (dup2(saved_fd, fileno(stderr)) < 0) ? errno : 0;
  YAC_ASSERT_F(
    !dup2_error, "could not restore stderr: %s",
    strerror(dup2_error));
  int const close_error = close(saved_fd) ? errno : 0;
  YAC_ASSERT_F(
    !close_error, "could not close the stderr duplicate: %s",
    strerror(close_error));
}

/* Test 12: verbose progress messages for the collective write mode */
static void utest_collective_verbose(int rank) {
  char const * dir = "collective_verbose_traces";
  char const * log = "collective_verbose_stderr.txt";

  /* 12a: with events */
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_WRITE_MODE", "buffered_per_io_rank", 1);
  setenv("YAC_PAK_TRACE_VERBOSE", "1", 1);
  setenv("YAC_PAK_TRACE_DIR", dir, 1);
  utest_set_io_ranks("0");

  int saved_stderr;
  utest_capture_stderr(log, rank, &saved_stderr);

  struct yac_pak * pak = yac_pak_new(MPI_COMM_WORLD, 64);
  yac_pak_set_component(pak, "tcomp", rank, 4);
  utest_record_events(pak, 1, 1);
  yac_pak_delete(pak);

  if (rank == 0) utest_restore_stderr(saved_stderr);
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    if (utest_file_contains(log, "event(s) written to") != 1)
      PUT_ERR("  FAIL: verbose: events-written message missing");
    if (utest_file_contains(log, "trace_io") != 1)
      PUT_ERR(
        "  FAIL: verbose: message does not name the io files");
    yac_pak_file_remove(log, 0);
  }

  utest_cleanup(dir, rank);

  /* 12b: without events */
  setenv("YAC_PAK_TRACE", "1", 1);
  setenv("YAC_PAK_TRACE_WRITE_MODE", "buffered_per_io_rank", 1);
  setenv("YAC_PAK_TRACE_VERBOSE", "1", 1);
  setenv("YAC_PAK_TRACE_DIR", dir, 1);
  utest_set_io_ranks("0");

  utest_capture_stderr(log, rank, &saved_stderr);

  pak = yac_pak_new(MPI_COMM_WORLD, 64);
  yac_pak_set_component(pak, "tcomp", rank, 4);
  yac_pak_delete(pak);

  if (rank == 0) utest_restore_stderr(saved_stderr);
  MPI_Barrier(MPI_COMM_WORLD);

  if (rank == 0) {
    if (utest_file_contains(log, "no events recorded") != 1)
      PUT_ERR(
        "  FAIL: verbose: no-events message missing");
    if (utest_file_contains(log, "left unchanged") != 1)
      PUT_ERR(
        "  FAIL: verbose: left-unchanged wording missing");
    yac_pak_file_remove(log, 0);
  }

  utest_cleanup(dir, rank);
}

int main(void) {
  MPI_Init(NULL, NULL);

  int rank, size;
  MPI_Comm_rank(MPI_COMM_WORLD, &rank);
  MPI_Comm_size(MPI_COMM_WORLD, &size);

  if (size != NUM_RANKS) {
    fputs("Wrong number of processes (must be 4)\n", stderr);
    MPI_Finalize();
    return EXIT_FAILURE;
  }

  utest_clear_trace_env();
  utest_clear_yac_io_env();

  utest_collective_basic(rank);
  utest_collective_multi_io(rank);
  utest_collective_metadata(rank);
  utest_collective_empty(rank);
  utest_collective_stride(rank);
  utest_collective_repeated_flush(rank);
  utest_collective_no_flush_time(rank);
  utest_collective_empty_slices(rank);
  utest_collective_no_autoflush(rank);
  utest_collective_alias(rank);
  utest_collective_stale_file(rank);
  utest_collective_verbose(rank);

  MPI_Finalize();
  return TEST_EXIT_CODE;
}
