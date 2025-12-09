// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

#include <mpi.h>

// acx_mpi_job_count=2

int main(int argc, char **argv) {

  // init mpi
  MPI_Init(&argc, &argv);

  int comm_rank, comm_size;
  MPI_Comm_rank(MPI_COMM_WORLD, &comm_rank);
  MPI_Comm_size(MPI_COMM_WORLD, &comm_size);

  if (comm_size != 2) {
    fputs("wrong number of processes\n", stderr);
    MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
  }

  #define TEST_ALLREDUCE(TYPE, MPI_TYPE, MAX_VAL, FMT) \
    { \
      TYPE send_data[2] = {MAX_VAL, MAX_VAL}; \
      send_data[comm_rank] = 0; \
      \
      TYPE recv_data[2] = {13, 13}; \
      \
      MPI_Allreduce(send_data, recv_data, 2, MPI_TYPE, MPI_MIN, \
                    MPI_COMM_WORLD); \
      \
      if ((recv_data[0] != 0) || (recv_data[1] != 0)) { \
        fprintf(stderr, \
                "ERROR in MPI_Allreduce (" #MPI_TYPE "): " \
                "recv_data = [%" FMT "; %" FMT "] (expected [0,0])\n", \
                recv_data[0], recv_data[1]); \
        MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE); \
      } \
    }

  TEST_ALLREDUCE(uint64_t, MPI_UINT64_T, UINT64_MAX, PRIu64)

  // test all potential values for yac_int
  TEST_ALLREDUCE(int, MPI_INT, INT_MAX, "d")
  TEST_ALLREDUCE(long, MPI_LONG, LONG_MAX, "ld")
  TEST_ALLREDUCE(long long, MPI_LONG_LONG, LLONG_MAX, "lld")

  // finalise mpi
  MPI_Barrier(MPI_COMM_WORLD);
  MPI_Finalize();

  return EXIT_SUCCESS;
}
