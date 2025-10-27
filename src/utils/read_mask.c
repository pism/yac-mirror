// Copyright (c) 2025 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <stdio.h>
#include <stdlib.h>

#include "grids/basic_grid.h"
#include "io_utils.h"
#include "utils_common.h"
#include "yac_mpi_internal.h"

#define YAC_NETCDF_ENABLED
#ifdef YAC_NETCDF_ENABLED
#include <netcdf.h>

// taken from scales-ppm library
// https://www.dkrz.de/redmine/projects/scales-ppm
static inline int
partition_idx_from_element_idx(yac_int element_idx, size_t num_elements,
                               int num_partitions) {

  return (int)((((unsigned long)element_idx) * ((unsigned long)num_partitions) +
                (unsigned long)num_partitions - 1) /
               ((unsigned long)num_elements));
}

size_t yac_read_netcdf_1d_int_mask_parallel(
  char const * filename, char const * var_name, int valid_value, MPI_Comm comm,
  struct yac_basic_grid * basic_grid) {

  int comm_rank, comm_size;

  MPI_Comm_rank(comm, &comm_rank);
  MPI_Comm_size(comm, &comm_size);

  int local_is_io, * io_ranks, num_io_ranks;
  yac_get_io_ranks(comm, &local_is_io, &io_ranks, &num_io_ranks);

  size_t read_local_start = 0;
  size_t read_num_local = 0;
  int * read_mask = NULL;
  size_t mask_size;

  if (local_is_io) {

    unsigned long io_proc_idx = ULONG_MAX;
    for (int i = 0; (i < num_io_ranks) && (io_proc_idx == ULONG_MAX); ++i)
      if (io_ranks[i] == comm_rank)
        io_proc_idx = (unsigned long)i;

    // open file
    int ncid;
    yac_nc_open(filename, NC_NOWRITE, &ncid);

    // get mask id
    int mask_id;
    yac_nc_inq_varid(ncid, var_name, &mask_id);

    // get mask dimensions
    int mask_ndims;
    int mask_dimids[NC_MAX_VAR_DIMS];
    YAC_HANDLE_ERROR(
      nc_inq_var(
        ncid, mask_id, NULL, NULL, &mask_ndims, mask_dimids, NULL));

    // get mask size
    mask_size = 1;
    for (int i = 0; i < mask_ndims; ++i) {
      size_t dimlen;
      YAC_HANDLE_ERROR(
        nc_inq_dimlen(ncid, mask_dimids[i], &dimlen));
      mask_size *= dimlen;
    }

    // determine local range for cell
    read_local_start =
      ((unsigned long)mask_size * io_proc_idx) / (unsigned long)num_io_ranks;
    read_num_local =
      ((unsigned long)mask_size * (io_proc_idx+1)) /
       (unsigned long)num_io_ranks - (unsigned long)read_local_start;

works only for 1D...

    // read the mask
    read_mask = xmalloc(read_num_local * sizeof(*read_mask));
    YAC_HANDLE_ERROR(
      nc_get_vara_int(
        ncid, mask_id, &read_local_start, &read_num_local, read_mask));

    // apply "valid_value" to mask
    for (size_t i = 0; i < read_num_local; ++i)
      read_mask[i] = read_mask[i] == valid_value;
  } else {
    read_mask = xmalloc(1 * sizeof(*read_mask));
  }

  // broadcast global size of mask
  yac_mpi_call(
    MPI_Bcast(&mask_size, 1, YAC_MPI_SIZE_T, io_ranks[0], comm), comm);

  // get information about global cell ids in the local part of the basic grid
  yac_int * cell_ids =
    yac_basic_grid_get_data(basic_grid)->cell_ids;
  size_t n_cells =
    yac_basic_grid_get_data(basic_grid)->num_total_cells;
  YAC_ASSERT_F(
    cell_ids != NULL,
    "ERROR(yac_read_netcdf_1d_int_mask_parallel): "
    "undefined global ids for grid \"%s\"",
    yac_basic_grid_get_name(basic_grid));

  // determine process that read mask values of the local cells
  int * send_count = xcalloc((size_t)comm_size, sizeof(*send_count));
  int * recv_count = xcalloc((size_t)comm_size, sizeof(*recv_count));
  for (size_t i = 0; i < n_cells; ++i) {
    YAC_ASSERT_F(
      cell_ids[i] < (yac_int)mask_size,
      "ERROR(yac_read_netcdf_1d_int_mask_parallel): "
      "global cell id %" XT_INT_FMT "of grid \"%s\" exceed mask size of %zu",
      cell_ids[i], yac_basic_grid_get_name(basic_grid), mask_size);
    send_count[
      io_ranks[
        partition_idx_from_element_idx(
          cell_ids[i], mask_size, num_io_ranks)]]++;
  }
  yac_mpi_call(
    MPI_Alltoall(send_count, 1, MPI_INT, recv_count, 1, MPI_INT, comm), comm);
  int * send_displ = xmalloc((comm_size + 1) * sizeof(*send_displ));
  int * recv_displ = xmalloc(comm_size * sizeof(*recv_displ));
  int send_accum = 0, recv_accum = 0;
  for (int i = 0; i < comm_size; ++i) {
    send_displ[i+1] = send_accum;
    recv_displ[i] = recv_accum;
    send_accum += send_count[i];
    recv_accum += recv_count[i];
  }
  send_displ[0] = 0;
  size_t request_count = (size_t)recv_accum;
  
  // pack cell ids
  yac_int * send_id_buffer = xmalloc(n_cells * sizeof(*send_id_buffer));
  yac_int * recv_id_buffer = xmalloc(request_count * sizeof(*send_id_buffer));
  for (size_t i = 0; i < n_cells; ++i) {
    int pos =
      send_displ[
        io_ranks[
          partition_idx_from_element_idx(
            cell_ids[i], mask_size, num_io_ranks)]+1]++;
    send_id_buffer[pos] = cell_ids[i];
  }

  // exchange cell ids
  yac_mpi_call(
    MPI_Alltoallv(
      send_id_buffer, send_count, send_displ, yac_int_dt,
      recv_id_buffer, recv_count, recv_displ, yac_int_dt, comm), comm);

  // pack mask
  int * send_mask_buffer = xmalloc(request_count * sizeof(*send_mask_buffer));
  int * recv_mask_buffer = xmalloc(n_cells * sizeof(*recv_mask_buffer));
  for (size_t i = 0; i < request_count; ++i)
    send_mask_buffer[i] =
      read_mask[(size_t)recv_id_buffer[i] - read_local_start];

  // exchange mask
  yac_mpi_call(
    MPI_Alltoallv(
      send_mask_buffer, recv_count, recv_displ, yac_int_dt,
      recv_mask_buffer, send_count, send_displ, yac_int_dt, comm), comm);

  // unpack mask buffer
  int * local_mask = xmalloc(n_cells * sizeof(*local_mask));
  for (size_t i = 0; i < n_cells; ++i) {
    int pos =
      send_displ[
        io_ranks[
          partition_idx_from_element_idx(
            cell_ids[i], mask_size, num_io_ranks)]]++;
    local_mask[i] = recv_mask_buffer[pos];
  }

  free(io_ranks);

  return
    yac_basic_grid_add_mask_nocpy(
      basic_grid, YAC_LOC_CELL, local_mask, var_name);
}

#else

size_t yac_read_netcdf_1d_mask_parallel(
  char const * filename, char const * var_name, int valid_value, MPI_Comm comm,
  struct yac_basic_grid * basic_grid) {

  UNUSED(filename);
  UNUSED(var_name);
  UNUSED(valid_value);
  UNUSED(comm);
  UNUSED(basic_grid);
  die(
    "ERROR(yac_read_netcdf_1d_mask_parallel):"
    "YAC is built withouth the NetCDF support");
  return SIZE_MAX;
}

#endif // YAC_NETCDF_ENABLED