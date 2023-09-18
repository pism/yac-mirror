/**
 * @file io_utils.c
 *
 * @copyright Copyright  (C)  2020 Moritz Hanke <hanke@dkrz.de>
 *                                 Thomas Jahns <jahns@dkrz.de>
 *
 * @version 1.0
 * @author Moritz Hanke <hanke@dkrz.de>
 *         Thomas Jahns <jahns@dkrz.de>
 */
/*
 * Keywords:
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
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

#include "io_utils.h"
#include "math.h"

void yac_get_io_ranks(
  MPI_Comm comm, int * local_is_io, int ** io_ranks, int * num_io_ranks_) {

  int rank, size;
  yac_mpi_call(MPI_Comm_rank(comm, &rank), comm);
  yac_mpi_call(MPI_Comm_size(comm, &size), comm);

  // create one communicator per node
  MPI_Comm node_comm;
  yac_mpi_call(
    MPI_Comm_split_type(
      comm, MPI_COMM_TYPE_SHARED, rank, MPI_INFO_NULL, &node_comm), comm);

  // determine rank within node comm
  int node_rank;
  yac_mpi_call(MPI_Comm_rank(node_comm, &node_rank), node_comm);

  yac_mpi_call(MPI_Comm_free(&node_comm), comm);

  int local_is_io_rank = node_rank == 0;

  // determine root ranks on all nodes
  int * is_io_rank = xmalloc((size_t)size * sizeof(*is_io_rank));
  yac_mpi_call(
    MPI_Allgather(
      &local_is_io_rank, 1, MPI_INT, is_io_rank, 1, MPI_INT, comm), comm);

  // compress is_io_rank into io_ranks
  int num_io_ranks = 0;
  for (int i = 0; i < size; ++i)
    if (is_io_rank[i]) is_io_rank[num_io_ranks++] = i;

  *local_is_io = local_is_io_rank;
  *io_ranks = xrealloc(is_io_rank, (size_t)num_io_ranks * sizeof(**io_ranks));
  *num_io_ranks_ = num_io_ranks;
}

static int determine_io_proc_step(int comm_size) {


  // node sizes have to decrease
  // last one has to be one
  static int const node_sizes[] = {36, 24, 16, 12, 8, 6, 4, 2, 1};

  // estimate the number of processes per node
  int const * num_procs_per_node = node_sizes;
  while (comm_size % *num_procs_per_node) ++num_procs_per_node;

  int num_nodes = comm_size / *num_procs_per_node;
  int num_io_procs = MIN(num_nodes, 64);
  return
    ((num_nodes + num_io_procs - 1) / num_io_procs) * (*num_procs_per_node);
}

int yac_is_io_proc(
  int * io_proc_step_, MPI_Comm comm, int * num_io_procs, int * io_idx) {

  int comm_rank, comm_size;
  yac_mpi_call(MPI_Comm_rank(comm, &comm_rank), comm);
  yac_mpi_call(MPI_Comm_size(comm, &comm_size), comm);

  int io_proc_step;

  // determine io_proc_step
  if (*io_proc_step_ <= 0) {
    *io_proc_step_ = (io_proc_step = determine_io_proc_step(comm_size));
  } else {
    io_proc_step = *io_proc_step_;
  }

  // compute which procs does io
  *num_io_procs = (comm_size + io_proc_step - 1) / io_proc_step;
  *io_idx = comm_rank / io_proc_step;
  return !(comm_rank % io_proc_step);
}

void yac_nc_open(const char * path, int omode, int * ncidp) {

  YAC_ASSERT_F(
    yac_file_exists(path),
    "ERROR(yac_nc_open): file \"%s\" does not exist", path);
#ifdef YAC_NETCDF_ENABLED
  HANDLE_ERROR(nc_open(path, omode, ncidp));
#else
  UNUSED(path);
  UNUSED(omode);
  UNUSED(ncidp);
  die("ERROR(yac_nc_open): YAC was compiled without support for NETCDF");
#endif
}

void yac_nc_create(const char * path, int cmode, int * ncidp) {

#ifdef YAC_NETCDF_ENABLED
  int status = nc_create(path, cmode, ncidp);
  YAC_ASSERT_F(
    status == NC_NOERR,
    "ERROR(yac_nc_create): failed to create file \"%s\" "
    "(NetCDF error message: \"%s\")", path, nc_strerror(status));
#else
  UNUSED(path);
  UNUSED(cmode);
  UNUSED(ncidp);
  die("ERROR(yac_nc_create): YAC was compiled without support for NETCDF");
#endif
}

void yac_nc_inq_varid(int ncid, char const * name, int * varidp) {

#ifdef YAC_NETCDF_ENABLED
  int status = nc_inq_varid(ncid, name, varidp);

  if (status == NC_ENOTVAR) {
    size_t pathlen;
    char path[256];
    HANDLE_ERROR(nc_inq_path(ncid, &pathlen, path));
    YAC_ASSERT_F(
      0, "ERROR(yac_nc_inq_varid): variable \"%s\" could not be found in file \"%s\"",
      name, path);
  }
#else
  UNUSED(ncid);
  UNUSED(name);
  UNUSED(varidp);
  die("ERROR(yac_nc_inq_varid): YAC was compiled without support for NETCDF");
#endif
}

