// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "yac_pak.h"
#include "yac_pak_internal.h"
#include "yac_mpi_common.h"
#include "ensure_array_size.h"
#include "utils_core.h"

/* Performance timers: a feature separate from event tracing, not used yet.
 * TODO: Extend and add tests for timer functionality */

int yac_pak_register(struct yac_pak * pak, char const * name) {
  if (!pak) return -1;
  ENSURE_ARRAY_SIZE(pak->timers, pak->cap_timers, pak->num_timers + 1);
  pak->timers[pak->num_timers].name = yac_string_dup(name);
  pak->timers[pak->num_timers].total = 0.0;
  pak->timers[pak->num_timers].count = 0;
  pak->timers[pak->num_timers].start = 0.0;
  pak->timers[pak->num_timers].running = 0;
  return pak->num_timers++;
}

int yac_pak_start(struct yac_pak * pak, int idx) {
  if (!pak) return -1;
  if ((size_t)idx >= pak->num_timers) return -1;
  pak->timers[idx].start = MPI_Wtime();
  pak->timers[idx].running = 1;
  return 0;
}

int yac_pak_stop(struct yac_pak * pak, int idx) {
  if (!pak) return -1;
  if ((size_t)idx >= pak->num_timers) return -1;
  if (!pak->timers[idx].running) return -1;
  double const dt = MPI_Wtime() - pak->timers[idx].start;
  pak->timers[idx].total += dt;
  pak->timers[idx].count += 1;
  pak->timers[idx].running = 0;
  return 0;
}

int yac_pak_report(struct yac_pak * pak, FILE * out) {
  if (!pak) return -1;
  if (!out) out = stdout;
  if (!pak->timers) return -1;
  int comm_size = 1;
  typedef struct { double val; int rank; } double_int_t;
  yac_mpi_call(MPI_Comm_size(pak->comm, &comm_size), pak->comm);
  for (size_t i = 0; i < pak->num_timers; ++i) {
    double const local_total = pak->timers[i].total;
    int const local_count = pak->timers[i].count;
    double global_sum_total = 0.0;
    int global_sum_count = 0;
    double_int_t const local_loc = {local_total, pak->rank};
    double_int_t global_min_loc, global_max_loc;

    yac_mpi_call(MPI_Allreduce(&local_total, &global_sum_total,
      1, MPI_DOUBLE, MPI_SUM, pak->comm), pak->comm);
    yac_mpi_call(MPI_Allreduce(&local_loc, &global_min_loc,
      1, MPI_DOUBLE_INT, MPI_MINLOC, pak->comm), pak->comm);
    yac_mpi_call(MPI_Allreduce(&local_loc, &global_max_loc,
      1, MPI_DOUBLE_INT, MPI_MAXLOC, pak->comm), pak->comm);
    yac_mpi_call(MPI_Allreduce(&local_count, &global_sum_count,
      1, MPI_INT, MPI_SUM, pak->comm), pak->comm);
    double const avg = global_sum_total / (double)comm_size;
    if (pak->rank == 0) {
      fprintf(out,
        "Timer '%s': total_sum=%.6f,"
        " min=%.6f(rank %d), max=%.6f(rank %d),"
        " avg(per-rank)=%.6f, total_counts=%d\n",
        pak->timers[i].name, global_sum_total,
        global_min_loc.val, global_min_loc.rank,
        global_max_loc.val, global_max_loc.rank,
        avg, global_sum_count);
    }
  }
  return 0;
}

/**
 * Release the timers of \p pak.
 *
 * \param[in,out] pak YAC PAK object
 */
void yac_pak_timers_free(struct yac_pak * pak) {
  for (size_t i = 0; i < pak->num_timers; ++i)
    free(pak->timers[i].name);
  free(pak->timers);
  pak->timers = NULL;
  pak->num_timers = 0;
  pak->cap_timers = 0;
}
