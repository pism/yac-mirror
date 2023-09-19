/**
 * @file test_io_config.c
 *
 * @copyright Copyright  (C)  2023 DKRZ, MPI-M
 *
 * @author Moritz Hanke <hanke@dkrz.de>
 *         Rene Redler  <rene.redler@mpimet.mpg.de>
 *         Nils-Arne Dreier <dreier@dkrz.de>
 *
 */
/*
 * Keywords:
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler <rene.redler@mpimet.mpg.de>
 *             Nils-Arne Dreier <dreier@dkrz.de>
 * URL: https://dkrz-sw.gitlab-pages.dkrz.de/yac/
 *
 * This file is part of YAC.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are  permitted provided that the following conditions are
 * met:
 *
 * Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
 *
 * Redistributions in binary form must reproduce the above copyright
 * notice, this list of conditions and the following disclaimer in the
 * documentation and/or other materials provided with the distribution.
 *
 * Neither the name of the DKRZ GmbH nor the names of its contributors
 * may be used to endorse or promote products derived from this software
 * without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS
 * IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
 * TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
 * PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER
 * OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include <stdio.h>
#include <stdlib.h>

#include <mpi.h>

#include "tests.h"

#include "io_utils.h"

static void check_io_config(
  MPI_Comm comm, int ref_local_is_io, int * ref_io_ranks, int ref_num_io_ranks);

int main(void) {

  MPI_Init(NULL, NULL);

  int comm_rank, comm_size;
  MPI_Comm_rank(MPI_COMM_WORLD, &comm_rank);
  MPI_Comm_size(MPI_COMM_WORLD, &comm_size);

  if (comm_size != 12) {
    PUT_ERR("ERROR: wrong number of processes");
    MPI_Finalize();
    return TEST_EXIT_CODE;
  }

  { // rank list

    // clear environment
    clearenv();

    setenv("YAC_IO_RANK_LIST", "1,3,5,7,9,11", 1);

    int ref_local_is_io = comm_rank & 1;
    int ref_io_ranks[] = {1,3,5,7,9,11};
    int ref_num_io_ranks = (int)(sizeof(ref_io_ranks) / sizeof(ref_io_ranks[0]));

    check_io_config(
      MPI_COMM_WORLD, ref_local_is_io, ref_io_ranks, ref_num_io_ranks);
  }

  { // rank list (order of processes in reversed compared to MPI_COMM_WORLD)

    // clear environment
    clearenv();

    setenv("YAC_IO_RANK_LIST", "0,1,4,7", 1);

    MPI_Comm reverse_world_comm;
    MPI_Comm_split(
      MPI_COMM_WORLD, 1, comm_size - comm_rank, &reverse_world_comm);

    int ref_local_is_io = (comm_rank == 0) || (comm_rank == 1) ||
                          (comm_rank == 4) || (comm_rank == 7);
    int ref_io_ranks[] = {4,7,10,11};
    int ref_num_io_ranks = (int)(sizeof(ref_io_ranks) / sizeof(ref_io_ranks[0]));

    check_io_config(
      reverse_world_comm, ref_local_is_io, ref_io_ranks, ref_num_io_ranks);

    MPI_Comm_free(&reverse_world_comm);
  }

  { // rank list (comm contains only a subset of MPI_COMM_WORLD)

    // clear environment
    clearenv();

    setenv("YAC_IO_RANK_LIST", "1,4,7,10", 1);

    int is_in_subgroup = (comm_rank >= 4) && (comm_rank <= 7);
    MPI_Comm sub_world_comm;
    MPI_Comm_split(
      MPI_COMM_WORLD, is_in_subgroup, comm_rank, &sub_world_comm);

    int ref_local_is_io = (comm_rank == 4) || (comm_rank == 7);
    int ref_io_ranks[] = {0,3};
    int ref_num_io_ranks = (int)(sizeof(ref_io_ranks) / sizeof(ref_io_ranks[0]));

    if (is_in_subgroup)
      check_io_config(
        sub_world_comm, ref_local_is_io, ref_io_ranks, ref_num_io_ranks);

    MPI_Comm_free(&sub_world_comm);
  }

  { // rank list + maximum number of io ranks

    // clear environment
    clearenv();

    setenv("YAC_IO_RANK_LIST", "1,3,5,7,9,11", 1);
    setenv("YAC_IO_MAX_NUM_RANKS", "3", 1);

    int ref_local_is_io = (comm_rank == 1) || (comm_rank == 3) ||
                          (comm_rank == 5);
    int ref_io_ranks[] = {1,3,5};
    int ref_num_io_ranks = (int)(sizeof(ref_io_ranks) / sizeof(ref_io_ranks[0]));

    check_io_config(
      MPI_COMM_WORLD, ref_local_is_io, ref_io_ranks, ref_num_io_ranks);
  }

  { // rank list + rank exclude list

    // clear environment
    clearenv();

    setenv("YAC_IO_RANK_LIST", "0,1,2,3,4,5,6,7,8,9,10,11", 1);
    setenv("YAC_IO_RANK_EXCLUDE_LIST", "0,2,4,6,8,10", 1);

    int ref_local_is_io = comm_rank & 1;
    int ref_io_ranks[] = {1,3,5,7,9,11};
    int ref_num_io_ranks = (int)(sizeof(ref_io_ranks) / sizeof(ref_io_ranks[0]));

    check_io_config(
      MPI_COMM_WORLD, ref_local_is_io, ref_io_ranks, ref_num_io_ranks);
  }

  { // rank list + rank exclude list + sub-communicator

    // clear environment
    clearenv();

    setenv("YAC_IO_RANK_LIST", "0,1,2,3,4,5,6,7,8,9,10,11", 1);
    setenv("YAC_IO_RANK_EXCLUDE_LIST", "0,2,4,6,8,10", 1);

    int is_in_subgroup = (comm_rank >= 4) && (comm_rank <= 7);
    MPI_Comm sub_world_comm;
    MPI_Comm_split(
      MPI_COMM_WORLD, is_in_subgroup, comm_rank, &sub_world_comm);

    int ref_local_is_io = (comm_rank & 1) && is_in_subgroup;
    int ref_io_ranks[] = {1,3};
    int ref_num_io_ranks = (int)(sizeof(ref_io_ranks) / sizeof(ref_io_ranks[0]));

    if (is_in_subgroup)
      check_io_config(
        sub_world_comm, ref_local_is_io, ref_io_ranks, ref_num_io_ranks);

    MPI_Comm_free(&sub_world_comm);
  }

  MPI_Finalize();

  return TEST_EXIT_CODE;
}

static void check_io_config(
  MPI_Comm comm, int ref_local_is_io, int * ref_io_ranks, int ref_num_io_ranks) {

  int local_is_io;
  int * io_ranks;
  int num_io_ranks;
  yac_get_io_ranks(comm, &local_is_io, &io_ranks, &num_io_ranks);

  int comm_size;
  MPI_Comm_size(comm, &comm_size);

  int * flag = calloc((size_t)comm_size, sizeof(*flag));

  if (ref_local_is_io != local_is_io)
    PUT_ERR("wrong local_is_io");
  if (ref_num_io_ranks != num_io_ranks)
    PUT_ERR("wrong num io ranks");

  for (int i = 0; i < num_io_ranks; ++i) {
    if (flag[io_ranks[i]])
      PUT_ERR("duplicated entry in io_ranks");
    flag[io_ranks[i]] = 1;
  }

  for (int i = 0; i < ref_num_io_ranks; ++i)
    if (!flag[ref_io_ranks[i]])
      PUT_ERR("wrong io_ranks");

  free(flag);
  free(io_ranks);
}
