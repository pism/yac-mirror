// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifdef HAVE_CONFIG_H
// Get the definition of the 'restrict' keyword.
#include "config.h"
#endif

#include <float.h>
#include <limits.h>
#include <string.h>

#include "interpolation/methods/interp_method_internal.h"
#include "interpolation/methods/interp_method_config_internal.h"
#include "interpolation/methods/interp_method_utils.h"
#include "interpolation/methods/interp_method_spmap.h"
#include "parameter/param_distance.h"
#include "parameter/param_dble.h"
#include "parameter/param_enum.h"
#include "parameter/param_int.h"
#include "parameter/param_list.h"
#include "parameter/param_oneof.h"
#include "parameter/param_str.h"
#include "parameter/param_struct.h"
#include "ensure_array_size.h"
#include "area.h"
#include "io_utils.h"
#include "point_selection.h"
#include "yac_mpi_internal.h"
#include "yac_mpi_common.h"

static size_t do_search_spmap(struct interp_method * method,
                              struct yac_interp_grid * interp_grid,
                              size_t * tgt_points, size_t count,
                              struct yac_interp_weights * weights,
                              int * interpolation_complete);
static void delete_spmap(struct interp_method * method);

static struct interp_method_vtable
  interp_method_spmap_vtable = {
    .do_search = do_search_spmap,
    .delete = delete_spmap
};

/**
 * Datatype used to store a single link
 * (reference to source and target cell and the associated weight).
 * Using this datatye makes links easily comparable, which produces
 * decomposition independent weight order, if the compare is based on
 * user-provided global ids.
 */
typedef struct interp_link {
  size_t tgt_point;
  struct {
    yac_int global;
    size_t local;
  } src_point;
  double weight;
} InterpLink;

struct yac_spmap_cell_area_config {
  enum yac_interp_spmap_cell_area_provider type;
  union {
    struct {
      double sphere_radius; // used for computing the cell areas
    } yac;
    struct yac_spmap_cell_area_file_config {
      char const * filename;
      char const * varname;
      int min_global_id;
    } file_config;        // used for read the cell areas from file
  };
};

static struct yac_spmap_cell_area_config cell_area_config_default =
  {.type = YAC_INTERP_SPMAP_CELL_AREA_YAC,
   .yac.sphere_radius = YAC_INTERP_SPMAP_SPHERE_RADIUS_DEFAULT};

struct yac_spmap_scale_config {
  enum yac_interp_spmap_scale_type type;
  struct yac_spmap_cell_area_config * src;
  struct yac_spmap_cell_area_config * tgt;
};

static struct yac_spmap_scale_config spmap_scale_config_default =
  {.type = YAC_INTERP_SPMAP_SCALE_TYPE_DEFAULT,
   .src = NULL,
   .tgt = NULL};

struct yac_interp_spmap_basic_config {
  double spread_distance;
  double max_search_distance;
  enum yac_interp_spmap_weight_type weight_type;
};

struct yac_interp_spmap_config {
  struct yac_interp_spmap_basic_config basic;
  struct yac_spmap_scale_config scale_config;
};

static struct yac_interp_spmap_config spmap_config_default =
 {.basic = {
    .spread_distance = YAC_INTERP_SPMAP_SPREAD_DISTANCE_DEFAULT,
    .max_search_distance = YAC_INTERP_SPMAP_MAX_SEARCH_DISTANCE_DEFAULT,
    .weight_type = YAC_INTERP_SPMAP_WEIGHTED_DEFAULT,
  },
  .scale_config = {.type = YAC_INTERP_SPMAP_SCALE_TYPE_DEFAULT,
                   .src = YAC_INTERP_SPMAP_CELL_AREA_CONFIG_DEFAULT,
                   .tgt = YAC_INTERP_SPMAP_CELL_AREA_CONFIG_DEFAULT}};

struct yac_spmap_overwrite_config {
  struct yac_point_selection * src_point_selection;
  struct yac_interp_spmap_basic_config config;
};

static struct yac_spmap_overwrite_config overwrite_config_default =
  {.src_point_selection = NULL,
   .config = {
     .spread_distance = YAC_INTERP_SPMAP_SPREAD_DISTANCE_DEFAULT,
     .max_search_distance = YAC_INTERP_SPMAP_MAX_SEARCH_DISTANCE_DEFAULT,
     .weight_type = YAC_INTERP_SPMAP_WEIGHTED_DEFAULT,
   }};

/**
 * Internal runtime configuration of the SPMAP interpolation method.
 *
 * Bundles the default SPMAP configuration and optional overwrite
 * configurations selected by source-point criteria.
 */
struct interp_method_spmap_config {

  //! Default source and target area scaling configuration.
  struct yac_interp_spmap_config default_config;

  //! Array of overwrite configs (NULL-terminated)
  struct yac_spmap_overwrite_config ** overwrite_configs;
};

struct interp_method_spmap {

  struct interp_method_vtable * vtable;
  struct interp_method_spmap_config config;
};

static inline int compare_size_t(const void * a, const void * b) {

  size_t const * a_ = a, * b_ = b;

  return (*a_ > *b_) - (*b_ > *a_);
}

/**
 * Checks initial results from bounding circle search
 * (if spread_distance > 0.0) and removes target points that are not connected
 * with the initial search (single) search result or are too far away from it.
 * @param[in]     interp_grid
 * @param[in]     spread_distance          sin and cos values of spread distance
 * @param[in]     num_src_points           number of source points/initial
 *                                         target points
 * @param[in]     tgt_result_points        initial target result points (the
 *                                         one closest to the source point)
 * @param[in,out] num_tgt_per_src          number of bounding circle search
 *                                         results per source points/initial
 *                                         target point
 * @param[in,out] spread_tgt_result_points results of bounding circle search
 * @remark num_tgt_per_src and spread_tgt_result_points are updated by this
 *         routine
 */
static size_t check_tgt_result_points(
  struct yac_interp_grid * interp_grid, struct sin_cos_angle spread_distance,
  size_t num_src_points, size_t const * const tgt_result_points,
  size_t * num_tgt_per_src, size_t * spread_tgt_result_points) {

  struct yac_const_basic_grid_data * tgt_basic_grid_data =
    yac_interp_grid_get_basic_grid_data_tgt(interp_grid);
  size_t local_num_tgt_cells = tgt_basic_grid_data->count[YAC_LOC_CELL];
  yac_const_coordinate_pointer tgt_field_coords =
    yac_interp_grid_get_tgt_field_coords(interp_grid);
  yac_size_t_2_pointer edge_to_cell =
    yac_interp_grid_generate_tgt_edge_to_cell(interp_grid);

  enum {
    OUTSIDE = 0,   // not part of initial bounding circle search results
                   // --> not to be considered
    INCLUDED = 0,  // already included in the final list of target result points
    CANDIDATE = 1, // potential candidate based on initial bounding
                   // circle search results
  } * tgt_state =
    xmalloc(local_num_tgt_cells * sizeof(*tgt_state));

  size_t * curr_tgt_results = spread_tgt_result_points;
  size_t * curr_bnd_search_tgt_results = spread_tgt_result_points;

  size_t total_num_weights = 0;

  // for all source points
  for (size_t i = 0; i < num_src_points; ++i) {

    // first mark all target cell as being outside and the only set results
    // from the bounding circle search as potential candidates that can be
    // considered for the final result
    memset(
       tgt_state, OUTSIDE, local_num_tgt_cells * sizeof(*tgt_state));
     size_t curr_bnd_search_result_count = num_tgt_per_src[i];
     for (size_t j = 0; j < curr_bnd_search_result_count; ++j) {
       tgt_state[curr_bnd_search_tgt_results[j]] = CANDIDATE;
     }
     curr_bnd_search_tgt_results += curr_bnd_search_result_count;

    // add original results to list of final results
    size_t tgt_start_point = tgt_result_points[i];
    size_t curr_num_tgt_results = 1;
    curr_tgt_results[0] = tgt_start_point;
    tgt_state[tgt_start_point] = INCLUDED;
    double const * start_coord = tgt_field_coords[tgt_start_point];
    size_t * prev_added_tgts = curr_tgt_results;

    size_t prev_num_added_tgt = 0; // number of added targets in prev iteration
    size_t curr_num_added_tgt = 1; // number of added targets in curr iteration
    do {

      prev_added_tgts += prev_num_added_tgt;
      prev_num_added_tgt = curr_num_added_tgt;
      curr_num_added_tgt = 0;

      // for all targets that were added in the previous iteration
      for (size_t j = 0; j < prev_num_added_tgt; ++j) {

        // get target that was added in previous iteration
        size_t curr_tgt_result = prev_added_tgts[j];

        size_t const * curr_cell_to_edge =
          tgt_basic_grid_data->cell_to_edge +
          tgt_basic_grid_data->cell_to_edge_offsets[curr_tgt_result];
        size_t curr_num_edges =
          tgt_basic_grid_data->num_vertices_per_cell[curr_tgt_result];

        // for all neighbour cells
        for (size_t k = 0; k < curr_num_edges; ++k) {

          size_t * curr_edge_to_cell = edge_to_cell[curr_cell_to_edge[k]];
          size_t tgt_candidate =
            curr_edge_to_cell[curr_edge_to_cell[0] == curr_tgt_result];

          // if there actually is a cell (SIZE_MAX -> no cell) and
          // if the target is a potential candiate
          if ((tgt_candidate != SIZE_MAX) &&
              (tgt_state[tgt_candidate] == CANDIDATE)) {

            // add target if within spread distance
            struct sin_cos_angle distance =
              get_vector_angle_2(start_coord, tgt_field_coords[tgt_candidate]);
            if (compare_angles(distance, spread_distance) <= 0) {

              curr_tgt_results[curr_num_tgt_results] = tgt_candidate;
              ++curr_num_tgt_results;
              ++curr_num_added_tgt;

              // mark target as being included in the result list
              tgt_state[tgt_candidate] = INCLUDED;

            } else {

              // mark target as being to far away for the initial search result
              tgt_state[tgt_candidate] = OUTSIDE;
            }
          } // is valid new tgt
        } // num edges
      } // prev num added tgt

    } while (curr_num_added_tgt > 0); // continue until no new targets were added

    curr_tgt_results += curr_num_tgt_results;
    num_tgt_per_src[i] = curr_num_tgt_results;
    total_num_weights += curr_num_tgt_results;
  }

  free(edge_to_cell);
  free(tgt_state);

  return total_num_weights;
}

/**
 * Computes the weights
 * @param[in] interp_grid
 * @param[in] weight_type       determines how the source value is distribted
 *                              to the target points
 * @param[in] num_src_points    number of source points
 * @param[in] src_points        local indices of all interpolated source points
 * @param[in] num_tgt_per_src   number of target points to which each source
 *                              value is to be distributed
 * @param[in] total_num_tgt     total size of tgt_result_points or
 *                              SUM(num_tgt_per_src(:))
 * @param[in] tgt_result_points local indices of all targets
 * @returns weights associated with each entry in tgt_result_points
 */
static double * compute_weights(
  struct yac_interp_grid * interp_grid,
  enum yac_interp_spmap_weight_type weight_type, size_t num_src_points,
  size_t const * const src_points, size_t const * const num_tgt_per_src,
  size_t total_num_tgt, size_t const * const tgt_result_points) {

  double * weights = xmalloc(total_num_tgt * sizeof(*weights));

  switch (weight_type) {

    YAC_UNREACHABLE_DEFAULT("ERROR(do_search_spmap): invalid weight_type");

    // simple average
    case (YAC_INTERP_SPMAP_AVG): {
      for (size_t i = 0, offset = 0; i < num_src_points; ++i) {
        size_t curr_num_tgt = num_tgt_per_src[i];
        if (curr_num_tgt == 0) continue;
        if (curr_num_tgt > 1) {
          double curr_weight_data = 1.0 / (double)(curr_num_tgt);
          for (size_t j = 0; j < curr_num_tgt; ++j, ++offset) {
            weights[offset] = curr_weight_data;
          }
        } else {
          weights[offset] = 1.0;
          ++offset;
        }
      }
      break;
    }

    // distance weighted
    case (YAC_INTERP_SPMAP_DIST): {

      yac_const_coordinate_pointer src_field_coords =
        yac_interp_grid_get_src_field_coords(interp_grid, 0);
      yac_const_coordinate_pointer tgt_field_coords =
        yac_interp_grid_get_tgt_field_coords(interp_grid);

      // for each source point
      for (size_t i = 0, offset = 0; i < num_src_points; ++i) {

        size_t curr_num_tgt = num_tgt_per_src[i];

        if (curr_num_tgt == 0) continue;

        double * curr_weights = weights + offset;

        if (curr_num_tgt > 1) {

          size_t const * const  curr_result_points =
            tgt_result_points + offset;
          double const * curr_src_coord = src_field_coords[src_points[offset]];
          offset += curr_num_tgt;

          int match_flag = 0;

          for (size_t j = 0; j < curr_num_tgt; ++j) {

            double distance =
              get_vector_angle(
                (double*)curr_src_coord,
                (double*)tgt_field_coords[curr_result_points[j]]);

            if (distance < yac_angle_tol) {
              for (size_t k = 0; k < curr_num_tgt; ++k) curr_weights[k] = 0.0;
              curr_weights[j] = 1.0;
              match_flag = 1;
              break;
            }
            curr_weights[j] = 1.0 / distance;
          }

          if (!match_flag) {

            // compute scaling factor for the weights
            double inv_distance_sum = 0.0;
            for (size_t j = 0; j < curr_num_tgt; ++j)
              inv_distance_sum += curr_weights[j];
            double scale = 1.0 / inv_distance_sum;

            for (size_t j = 0; j < curr_num_tgt; ++j) curr_weights[j] *= scale;
          }
        } else {
          *curr_weights = 1.0;
          ++offset;
        }
      }
      break;
    }
  };

  return weights;
}

static void compute_cell_areas(
  struct yac_const_basic_grid_data * basic_grid_data,
  int const * required_cell_areas, double area_scale, char const * type,
  double * cell_areas) {

  struct yac_grid_cell grid_cell;
  yac_init_grid_cell(&grid_cell);

  size_t num_cells = basic_grid_data->count[YAC_LOC_CELL];

  for (size_t i = 0; i < num_cells; ++i) {
    if (required_cell_areas[i]) {
      yac_const_basic_grid_data_get_grid_cell(basic_grid_data, i, &grid_cell);
      double cell_area = yac_grid_cell_area(grid_cell) * area_scale;
      YAC_ASSERT_F(
        cell_area > YAC_AREA_TOL,
        "ERROR(get_cell_areas): "
        "area of %s cell (global id %"YAC_INT_FMT") is close to zero (%e)",
        type, basic_grid_data->ids[YAC_LOC_CELL][i], cell_area);
      cell_areas[i] = cell_area;
    } else {
      cell_areas[i] = 0.0;
    }
  }

  yac_free_grid_cell(&grid_cell);
}

static void dist_read_cell_areas(
  char const * filename, char const * varname, MPI_Comm comm,
  int * const io_ranks, int io_rank_idx, int num_io_ranks,
  double ** dist_cell_areas, size_t * dist_cell_areas_global_size) {

#ifndef YAC_NETCDF_ENABLED

  UNUSED(filename);
  UNUSED(varname);
  UNUSED(comm);
  UNUSED(io_ranks);
  UNUSED(io_rank_idx);
  UNUSED(num_io_ranks);

  *dist_cell_areas = NULL;
  *dist_cell_areas_global_size = 0;

  die(
    "ERROR(interp_method_spmap::dist_read_cell_areas): "
    "YAC is built without the NetCDF support");
#else

  if ((io_rank_idx >= 0) && (io_rank_idx < num_io_ranks)) {

    // open file
    int ncid;
    yac_nc_open(filename, NC_NOWRITE, &ncid);

    // get variable id
    int varid;
    yac_nc_inq_varid(ncid, varname, &varid);

    // get dimension ids
    int ndims;
    int dimids[NC_MAX_VAR_DIMS];
    YAC_HANDLE_ERROR(
      nc_inq_var(ncid, varid, NULL, NULL, &ndims, dimids, NULL));

    YAC_ASSERT_F(
      (ndims == 1) || (ndims == 2),
      "ERROR(dist_read_cell_areas): "
      "invalid number of dimensions for cell area variable \"%s\" from "
      "file \"%s\" (is %d, but should be either 1 or 2)",
      varname, filename, ndims);

    // get size of dimensions
    size_t dimlen[2];
    *dist_cell_areas_global_size = 1;
    for (int i = 0; i < ndims; ++i) {
      YAC_HANDLE_ERROR(nc_inq_dimlen(ncid, dimids[i], &dimlen[i]));
      YAC_ASSERT_F(
        dimlen[i] > 0,
        "ERROR(dist_read_cell_areas): "
        "invalid dimension size for cell area variable \"%s\" from "
        "file \"%s\" (is %zu, should by > 0)",
        varname, filename, dimlen[i]);
      *dist_cell_areas_global_size *= dimlen[i];
    }

    // compute start/count
    // (in 2D case we have to round a little bit and then adjust the
    //  data afterwards)
    size_t start[2], count[2], offset, read_size;
    size_t local_start =
      (size_t)(
        ((long long)*dist_cell_areas_global_size * (long long)io_rank_idx) /
        (long long)num_io_ranks);
    size_t local_count =
      (size_t)(
        ((long long)*dist_cell_areas_global_size *
          (long long)(io_rank_idx+1)) / (long long)num_io_ranks) - local_start;
    if (ndims == 1) {
      start[0] = local_start;
      count[0] = local_count;
      offset = 0;
      read_size = local_count;
    } else {
      start[0] = local_start / dimlen[1];
      count[0] =
        (local_start + local_count + dimlen[1] - 1) / dimlen[1] - start[0];
      start[1] = 0;
      count[1] = dimlen[1];
      offset = local_start - start[0] * dimlen[1];
      read_size = count[0] * count[1];
    }

    // read data
    *dist_cell_areas = xmalloc(read_size * sizeof(**dist_cell_areas));
    YAC_HANDLE_ERROR(
      nc_get_vara_double(ncid, varid, start, count, *dist_cell_areas));

    // adjust data if necessary
    if (ndims == 2)
      memmove(
        *dist_cell_areas, *dist_cell_areas + offset,
        local_count * sizeof(**dist_cell_areas));

    // close file
    YAC_HANDLE_ERROR(nc_close(ncid));

  } else {
    *dist_cell_areas = xmalloc(1*sizeof(**dist_cell_areas));
    *dist_cell_areas_global_size = 0;
  }

  yac_mpi_call(
    MPI_Bcast(
      dist_cell_areas_global_size, 1, YAC_MPI_SIZE_T, io_ranks[0], comm),
    comm);

#endif // YAC_NETCDF_ENABLED
}

static void read_cell_areas(
  struct yac_const_basic_grid_data * basic_grid_data,
  struct yac_spmap_cell_area_file_config file_config, MPI_Comm comm,
  int const * required_cell_areas, char const * type,
  double * cell_areas) {

  char const * routine = "read_cell_areas";

  size_t num_cells = basic_grid_data->count[YAC_LOC_CELL];

  // get io configuration
  int local_is_io, * io_ranks, num_io_ranks;
  yac_get_io_ranks(comm, &local_is_io, &io_ranks, &num_io_ranks);

  int comm_rank, comm_size;
  yac_mpi_call(MPI_Comm_rank(comm, &comm_rank), comm);
  yac_mpi_call(MPI_Comm_size(comm, &comm_size), comm);

  int io_rank_idx = 0;
  while ((io_rank_idx < num_io_ranks) &&
          (comm_rank != io_ranks[io_rank_idx]))
    ++io_rank_idx;
  YAC_ASSERT_F(
    !local_is_io || (io_rank_idx < num_io_ranks),
    "ERROR(%s): unable to determine io_rank_idx", routine);

  double * dist_cell_areas;
  size_t dist_cell_areas_global_size;

  // read the data on the io processes
  dist_read_cell_areas(
    file_config.filename, file_config.varname, comm,
    io_ranks, io_rank_idx, num_io_ranks,
    &dist_cell_areas, &dist_cell_areas_global_size);

  // count the number of locally required cell areas
  size_t num_required_cell_areas = 0;
  for (size_t i = 0; i < num_cells; ++i)
    if (required_cell_areas[i]) ++num_required_cell_areas;

  size_t * global_idx = xmalloc(num_required_cell_areas * sizeof(*global_idx));
  size_t * reorder_idx =
    xmalloc(num_required_cell_areas * sizeof(*reorder_idx));

  size_t * sendcounts, * recvcounts, * sdispls, * rdispls;
  yac_get_comm_buffers(
    1, &sendcounts, &recvcounts, &sdispls, &rdispls, comm);

  // determine global indices of locally required cell areas
  yac_int const * global_cell_ids = basic_grid_data->ids[YAC_LOC_CELL];
  int min_global_id = file_config.min_global_id;
  for (size_t i = 0, j = 0; i < num_cells; ++i) {
    if (required_cell_areas[i]) {
      YAC_ASSERT_F(
        global_cell_ids[i] >= min_global_id,
        "ERROR(%s): %s global id %" YAC_INT_FMT " is smaller than "
        "the minimum global id provided by the user (%d)",
        routine, type, global_cell_ids[i], min_global_id);
      size_t idx = (size_t)(global_cell_ids[i] - min_global_id);
      YAC_ASSERT_F(
        idx < dist_cell_areas_global_size,
        "ERROR(%s): %s global id %" YAC_INT_FMT " exceeds "
        "available size of array \"%s\" in file \"%s\" "
        "(min_global_id %d)", routine, type, global_cell_ids[i],
        file_config.varname, file_config.filename, file_config.min_global_id);
      global_idx[j] = idx;
      reorder_idx[j] = i;
      int dist_rank_idx =
        ((long long)idx * (long long)num_io_ranks +
         (long long)num_io_ranks - 1) / (long long)dist_cell_areas_global_size;
      sendcounts[io_ranks[dist_rank_idx]]++;
      ++j;
    }
  }
  free(io_ranks);

  yac_generate_alltoallv_args(
    1, sendcounts, recvcounts, sdispls, rdispls, comm);

  // sort required data by their global index
  yac_quicksort_index_size_t_size_t(
    global_idx, num_required_cell_areas, reorder_idx);

  // send required points to io processes
  size_t request_count = recvcounts[comm_size - 1] + rdispls[comm_size - 1];
  size_t * request_global_idx =
    xmalloc(request_count * sizeof(*request_global_idx));
  yac_alltoallv_p2p(
    global_idx, sendcounts, sdispls+1,
    request_global_idx, recvcounts, rdispls,
    sizeof(*global_idx), YAC_MPI_SIZE_T, comm, routine, __LINE__);
  free(global_idx);

  // pack requested cell areas
  double * requested_cell_areas =
    xmalloc(request_count * sizeof(*requested_cell_areas));
  size_t global_idx_offset =
    ((long long)io_rank_idx * (long long)dist_cell_areas_global_size) /
    (long long)num_io_ranks;
  for (size_t i = 0; i < request_count; ++i)
    requested_cell_areas[i] =
      dist_cell_areas[request_global_idx[i] - global_idx_offset];
  free(request_global_idx);
  free(dist_cell_areas);

  // return cell areas
  double * temp_cell_areas =
    xmalloc(num_required_cell_areas * sizeof(*temp_cell_areas));
  yac_alltoallv_p2p(
    requested_cell_areas, recvcounts, rdispls,
    temp_cell_areas, sendcounts, sdispls+1,
    sizeof(*requested_cell_areas), MPI_DOUBLE, comm, routine, __LINE__);
  free(requested_cell_areas);

  yac_free_comm_buffers(sendcounts, recvcounts, sdispls, rdispls);

  // unpack cell areas
  for (size_t i = 0; i < num_required_cell_areas; ++i)
    cell_areas[reorder_idx[i]] = temp_cell_areas[i];

  free(temp_cell_areas);
  free(reorder_idx);
}

/**
 * Gets cell areas for scaling either from file or compute them
 * (depending on configuration)
 * @param[in] basic_grid_data
 * @param[in] type             used for error message
 *                             (either "source" or "target");
 * @param[in] cell_area_config determines whether areas are written from file
 *                             or computed and contains additional
 *                             configuration specific to respective type
 * @param[in] comm             MPI communicator (required for parallel reading
 *                             of areas from file)
 * @param[in] required_points  local ids of cell for which the areas are
 *                             required
 * @param[in] num_required_points
 * @return cell areas
 */
static double * get_cell_areas(
  struct yac_const_basic_grid_data * basic_grid_data,
  char const * type, struct yac_spmap_cell_area_config const * cell_area_config,
  MPI_Comm comm, size_t const * required_points, size_t num_required_points) {

  size_t num_cells = basic_grid_data->count[YAC_LOC_CELL];

  // determine which cell areas are actually required
  int * required_cell_areas = xcalloc(num_cells, sizeof(*required_cell_areas));
  for (size_t i = 0; i < num_required_points; ++i)
    required_cell_areas[required_points[i]] = 1;

  // compute and scale cell areas
  double * cell_areas = xmalloc(num_cells * sizeof(*cell_areas));

  switch (cell_area_config->type) {

    YAC_UNREACHABLE_DEFAULT_F(
      "ERROR(get_cell_areas): unsupported %s cell area origin", type);

    case (YAC_INTERP_SPMAP_CELL_AREA_YAC): {

      double area_scale =
        cell_area_config->yac.sphere_radius *
        cell_area_config->yac.sphere_radius;
      compute_cell_areas(
        basic_grid_data, required_cell_areas, area_scale, type,
        cell_areas);
      break;
    }
    case (YAC_INTERP_SPMAP_CELL_AREA_FILE): {

      read_cell_areas(
        basic_grid_data, cell_area_config->file_config, comm,
        required_cell_areas, type, cell_areas);
    }
  };

  free(required_cell_areas);

  return cell_areas;
}

/**
 * Scale weights based on source/target cell areas depending on used
 * configuration.
 * @remark this is required if for example the source field contains data in
 *         kg/m^2 (a flux) but the target expects it in kg
 */
static void scale_weights(
  struct yac_interp_grid * interp_grid,
  struct yac_spmap_scale_config const * scale_config,
  size_t num_src_points, size_t const * src_points,
  size_t const * num_tgt_per_src, size_t const * tgt_points,
  size_t total_num_weights, double * weights) {

  // if there is no scaling
  if (scale_config->type == YAC_INTERP_SPMAP_NONE) return;

  // get cell areas if they are required
  double const * src_cell_areas =
    ((scale_config->type == YAC_INTERP_SPMAP_SRCAREA) ||
     (scale_config->type == YAC_INTERP_SPMAP_FRACAREA))?
      get_cell_areas(
        yac_interp_grid_get_basic_grid_data_src(interp_grid),
        "source", scale_config->src, yac_interp_grid_get_MPI_Comm(interp_grid),
        src_points, total_num_weights):NULL;
  double const * tgt_cell_areas =
    ((scale_config->type == YAC_INTERP_SPMAP_INVTGTAREA) ||
     (scale_config->type == YAC_INTERP_SPMAP_FRACAREA))?
      get_cell_areas(
        yac_interp_grid_get_basic_grid_data_tgt(interp_grid),
        "target", scale_config->tgt, yac_interp_grid_get_MPI_Comm(interp_grid),
        tgt_points, total_num_weights):NULL;

#define SCALE_WEIGHTS( \
  SRC_CELL_AREA, TGT_CELL_AREA) \
{ \
  for (size_t i = 0, offset = 0; i < num_src_points; ++i) { \
    size_t curr_num_tgt = num_tgt_per_src[i]; \
    for (size_t j = 0; j < curr_num_tgt; ++j, ++offset) { \
      weights[offset] *= SRC_CELL_AREA / TGT_CELL_AREA; \
    } \
  } \
}

  switch (scale_config->type) {
    YAC_UNREACHABLE_DEFAULT(
      "ERROR(scale_weights): invalid scale_type");
    case(YAC_INTERP_SPMAP_SRCAREA):
      SCALE_WEIGHTS(src_cell_areas[src_points[offset]], 1.0)
      break;
    case(YAC_INTERP_SPMAP_INVTGTAREA):
      SCALE_WEIGHTS(1.0, tgt_cell_areas[tgt_points[offset]])
      break;
    case(YAC_INTERP_SPMAP_FRACAREA):
      SCALE_WEIGHTS(
        src_cell_areas[src_points[offset]], tgt_cell_areas[tgt_points[offset]])
      break;
  }

  free((void*)src_cell_areas);
  free((void*)tgt_cell_areas);
}

/**
 * Applies spreading of source data based on initial search results
 * (single target per source)
 * @param[in]     interp_grid
 * @param[in]     basic_config
 * @param[in]     scale_config
 * @param[in]     num_src_points     number of source points
 * @param[in,out] src_points_        local ids of all source points, will be
 *                                   inflated to the total number of links and
 *                                   contain duplication of the source points
 *                                   (each source points is repeated by the
 *                                   number of links associated with it)
 * @param[in,out] tgt_result_points_ local ids of initial target search results
 *                                   (one target per source), will be updated
 *                                   by this routine and then contain multiple
 *                                   targets per source
 * @param[out]    weights_           weights for all links
 * @param[out]    total_num_weights_ total number of links
 */
static void spread_src_data(
  struct yac_interp_grid * interp_grid,
  struct yac_interp_spmap_basic_config const * basic_config,
  struct yac_spmap_scale_config const * scale_config,
  size_t num_src_points, size_t ** src_points_,
  size_t ** tgt_result_points_, double ** weights_,
  size_t * total_num_weights_) {

  // shortcut in case there is only a single "1.0" weight for all source points
  if ((basic_config->spread_distance <= 0) &&
      (scale_config->type == YAC_INTERP_SPMAP_NONE)) {

    *weights_ = xmalloc(num_src_points * sizeof(**weights_));
    for (size_t i = 0; i < num_src_points; ++i) (*weights_)[i] = 1.0;
    *total_num_weights_ = num_src_points;
    return;
  }

  size_t * src_points = *src_points_;
  size_t * tgt_result_points = *tgt_result_points_;

  size_t * num_tgt_per_src =
    xmalloc(num_src_points * sizeof(*num_tgt_per_src));
  size_t total_num_weights;

  // search for additional target points if spread distance is bigger than 0.0
  if (basic_config->spread_distance > 0.0) {

    double sin_spread_distance, cos_spread_distance;
    compute_sin_cos(
      basic_config->spread_distance,
      &sin_spread_distance, &cos_spread_distance);
    struct sin_cos_angle spread_distance =
      sin_cos_angle_new(sin_spread_distance, cos_spread_distance);
    yac_const_coordinate_pointer tgt_field_coords =
      yac_interp_grid_get_tgt_field_coords(interp_grid);

    struct bounding_circle * search_bnd_circles =
      xmalloc(num_src_points * sizeof(*search_bnd_circles));
    for (size_t i = 0; i < num_src_points; ++i) {
      memcpy(
        search_bnd_circles[i].base_vector,
        tgt_field_coords[tgt_result_points[i]], sizeof(*tgt_field_coords));
      search_bnd_circles[i].inc_angle = spread_distance;
      search_bnd_circles[i].sq_crd = DBL_MAX;
    }
    size_t * spread_tgt_result_points = NULL;

    // do bounding circle search around found tgt points
    // (ensures that all required target points are locally available)
    yac_interp_grid_do_bnd_circle_search_tgt(
      interp_grid, search_bnd_circles, num_src_points,
      &spread_tgt_result_points, num_tgt_per_src);
    free(search_bnd_circles);

    // remove target points which exceed the spread distance and only keep
    // targets that are connected to the original target point or other
    // target that have already been selected
    total_num_weights =
      check_tgt_result_points(
        interp_grid, spread_distance, num_src_points,
        tgt_result_points, num_tgt_per_src, spread_tgt_result_points);
    free((void*)tgt_result_points);
    tgt_result_points =
      xrealloc(
        spread_tgt_result_points,
        total_num_weights * sizeof(*spread_tgt_result_points));

    // adjust src_points (one source per target)
    size_t * new_src_points =
      xmalloc(total_num_weights * sizeof(*new_src_points));
    for (size_t i = 0, offset = 0; i < num_src_points; ++i)
      for (size_t j = 0, curr_src_point = src_points[i];
            j < num_tgt_per_src[i]; ++j, ++offset)
        new_src_points[offset] = curr_src_point;
    free((void*)src_points);
    src_points = new_src_points;

  } else {

    for (size_t i = 0; i < num_src_points; ++i) num_tgt_per_src[i] = 1;
    total_num_weights = num_src_points;
  }

  // compute weights
  double * weights =
    compute_weights(
      interp_grid, basic_config->weight_type, num_src_points, src_points,
      num_tgt_per_src, total_num_weights, tgt_result_points);

  // scale weights
  scale_weights(
    interp_grid, scale_config, num_src_points, src_points,
    num_tgt_per_src, tgt_result_points, total_num_weights, weights);

  free(num_tgt_per_src);

  // set return values
  *tgt_result_points_ = tgt_result_points;
  *src_points_ = src_points;
  *weights_ = weights;
  *total_num_weights_ = total_num_weights;
}

/**
 * Applies spmap to a set of given source points for a single basic+scale
 * configuration pair.
 */
static void do_search_spmap_(
  struct yac_interp_grid * interp_grid,
  struct yac_interp_spmap_basic_config const * basic_config,
  struct yac_spmap_scale_config const * scale_config,
  size_t * src_points, size_t num_src_points, yac_coordinate_pointer src_coords,
  InterpLink ** combined_result, size_t * combined_result_count) {

  // search for matching tgt points
  size_t * tgt_result_points =
    xmalloc(num_src_points * sizeof(*tgt_result_points));
  yac_interp_grid_do_nnn_search_tgt(
    interp_grid, src_coords, num_src_points, 1, tgt_result_points,
    (basic_config->max_search_distance == 0.0)?
      M_PI:basic_config->max_search_distance);

  // remove source points for which matching target point was found
  {
    size_t new_num_src_points = 0;
    for (size_t i = 0; i < num_src_points; ++i) {
      if (tgt_result_points[i] != SIZE_MAX) {
        if (i != new_num_src_points) {
          src_points[new_num_src_points] = src_points[i];
          tgt_result_points[new_num_src_points] =
            tgt_result_points[i];
        }
        ++new_num_src_points;
      }
    }
    num_src_points = new_num_src_points;
  }

  // spread the data from each source point to multiple target points
  double * weight_data;
  size_t total_num_weights;
  spread_src_data(
    interp_grid, basic_config, scale_config,
    num_src_points, &src_points, &tgt_result_points,
    &weight_data, &total_num_weights);

  // relocate source-target-point-pairs to dist owners of the respective
  // target points (these processes have the required target points in their
  // local list of target points that have to be interpolated)
  size_t result_count = total_num_weights;
  int to_tgt_owner = 1;
  yac_interp_grid_relocate_src_tgt_pairs(
    interp_grid, to_tgt_owner,
    0, &src_points, &tgt_result_points, &weight_data, &result_count);
  total_num_weights = result_count;

  // add interpolation links (src_point, tgt_point, weight) to combined list of
  // results
  *combined_result =
    xrealloc(
      *combined_result,
      (*combined_result_count + result_count) * sizeof(**combined_result));

  struct yac_const_basic_grid_data * src_basic_grid_data =
    yac_interp_grid_get_basic_grid_data_src(interp_grid);
  yac_int const * src_global_ids = src_basic_grid_data->ids[YAC_LOC_CELL];
  InterpLink * temp_result = *combined_result + *combined_result_count;
  for (size_t i = 0; i < result_count; ++i) {
    temp_result[i].src_point.local = src_points[i];
    temp_result[i].src_point.global = src_global_ids[src_points[i]];
    temp_result[i].tgt_point = tgt_result_points[i];
    temp_result[i].weight = weight_data[i];
  }
  *combined_result_count += result_count;

  free(tgt_result_points);
  free(weight_data);
  free(src_points);
}

static void src_point_selection_apply(
  struct yac_point_selection const * src_point_selection,
  size_t * src_points, size_t num_src_points,
  yac_coordinate_pointer src_coords,
  size_t ** selected_src_points, size_t * num_selected_src_points,
  yac_coordinate_pointer * selected_src_coords) {

  // get all matching source points
  yac_point_selection_apply(
    src_point_selection, src_coords, src_points, num_src_points,
    num_selected_src_points);

  // get the coordinates and point indices of the selected source points
  *selected_src_points =
    xmalloc(*num_selected_src_points * sizeof(**selected_src_points));
  memcpy(
    *selected_src_points, src_points + num_src_points - *num_selected_src_points,
    *num_selected_src_points * sizeof(**selected_src_points));
  *selected_src_coords = src_coords + num_src_points - *num_selected_src_points;
}

/**
 * Compare routine for objects of type InterpLink to be used by std::qsort
 */
static int compare_interp_link_tgt_point(void const * a, void const * b) {

  InterpLink const * link_a = (InterpLink const *)a;
  InterpLink const * link_b = (InterpLink const *)b;

  int ret =
    (link_a->tgt_point > link_b->tgt_point) -
    (link_a->tgt_point < link_b->tgt_point);
  if (ret) return ret;

  ret =
    (link_a->src_point.global > link_b->src_point.global) -
    (link_a->src_point.global < link_b->src_point.global);
  if (ret) return ret;

  return
    (link_a->weight > link_b->weight) -
    (link_a->weight < link_b->weight);
}

/// @brief basic routine for the computation of the interpolation weights
/// @param[in]     method                 abstract pointer to interpolation
///                                       method data
/// @param[in,out] interp_grid            interpolation grids information
/// @param[in,out] tgt_points             local indices of all target points
///                                       that are to be interpolated
/// @param[in]     tgt_point_count        number of entries in tgt_points
/// @param[in,out] weights                data structure containing the weights
/// @param[in]     interpolation_complete if it is one, no weights are to be
///                                       computed
/// @return number of target points for which an interpolation was generated
/// @remark entries in tgt_points are reordered such that successfully
///         interpolated target points are moved to the beginning of the array
static size_t do_search_spmap (struct interp_method * method,
                               struct yac_interp_grid * interp_grid,
                               size_t * tgt_points, size_t tgt_point_count,
                               struct yac_interp_weights * weights,
                               int * interpolation_complete) {

  if (*interpolation_complete) return 0;

  CHECK_SRC_FIELD_COUNT_SINGLE(interp_grid, do_search_spmap)

  CHECK_SRC_FIELD_LOCATION_CELL(interp_grid, do_search_spmap)

  CHECK_TGT_FIELD_LOCATION_CELL(interp_grid, do_search_spmap)

  // get coordinates of all source points
  size_t * src_points;
  size_t num_src_points;
  yac_interp_grid_get_src_points(
    interp_grid, 0, &src_points, &num_src_points);
  yac_coordinate_pointer src_coords = xmalloc(num_src_points * sizeof(*src_coords));
  yac_interp_grid_get_src_coordinates(
    interp_grid, src_points, num_src_points, 0, src_coords);

  struct yac_spmap_overwrite_config const * const * overwrite_configs =
    (struct yac_spmap_overwrite_config const * const *)
      ((struct interp_method_spmap*)method)->config.overwrite_configs;
  struct yac_spmap_scale_config const * default_scale_config =
    &((struct interp_method_spmap*)method)->config.default_config.scale_config;

  InterpLink * combined_result = NULL;
  size_t combined_result_count = 0;

  // for all alternative configurations
  for (size_t i = 0;
       (overwrite_configs != NULL) && (overwrite_configs[i] != NULL); ++i) {

    // extract source points matching the current criteria
    size_t * selected_src_points;
    size_t num_selected_src_points;
    yac_coordinate_pointer selected_src_coords;
    src_point_selection_apply(
      overwrite_configs[i]->src_point_selection,
      src_points, num_src_points, src_coords,
      &selected_src_points, &num_selected_src_points, &selected_src_coords);
    num_src_points -= num_selected_src_points;

    // apply source to target mapping to selected source points
    do_search_spmap_(
      interp_grid, &overwrite_configs[i]->config, default_scale_config,
      selected_src_points, num_selected_src_points, selected_src_coords,
      &combined_result, &combined_result_count);
  }

  // apply default configuration to remaining source points
  do_search_spmap_(
    interp_grid,
    &((struct interp_method_spmap*)method)->config.default_config.basic,
    default_scale_config, src_points, num_src_points, src_coords,
    &combined_result, &combined_result_count);
  free(src_coords);

  // sort source-target-point-pairs by target points
  qsort(
    combined_result, combined_result_count,
    sizeof(*combined_result), compare_interp_link_tgt_point);

  // generate num_src_per_tgt and determine list of unique target points
  size_t * num_src_per_tgt =
    xmalloc(combined_result_count * sizeof(*num_src_per_tgt));
  size_t * unique_result_tgt_points =
    xmalloc(combined_result_count * sizeof(*unique_result_tgt_points));
  size_t num_unique_result_tgt_points = 0;
  for (size_t i = 0; i < combined_result_count;) {
    size_t prev_i = i;
    size_t curr_tgt = combined_result[i].tgt_point;
    while (
      (i < combined_result_count) &&
      (curr_tgt == combined_result[i].tgt_point)) ++i;
    num_src_per_tgt[num_unique_result_tgt_points] = i - prev_i;
    unique_result_tgt_points[num_unique_result_tgt_points] = curr_tgt;
    ++num_unique_result_tgt_points;
  }
  num_src_per_tgt =
    xrealloc(
      num_src_per_tgt, num_unique_result_tgt_points * sizeof(*num_src_per_tgt));
  unique_result_tgt_points =
    xrealloc(
      unique_result_tgt_points,
      num_unique_result_tgt_points * sizeof(*unique_result_tgt_points));

  // match unique_result_tgt_points with target points that are supposed to
  // be interpolated
  qsort(tgt_points, tgt_point_count, sizeof(*tgt_points), compare_size_t);
  int * unused_tgt_point_flag =
    xmalloc(tgt_point_count * sizeof(*unused_tgt_point_flag));
  {
    size_t j = 0;
    for (size_t i = 0; i < num_unique_result_tgt_points; ++i) {
      size_t curr_result_tgt = unique_result_tgt_points[i];
      while ((j < tgt_point_count) && (tgt_points[j] < curr_result_tgt)) {
        unused_tgt_point_flag[j++] = 1;
      }
      YAC_ASSERT(
        (j < tgt_point_count) && (curr_result_tgt == tgt_points[j]),
        "ERROR(do_search_spmap): "
        "required target points already in use or not available")
      unused_tgt_point_flag[j++] = 0;
    }
    for (; j < tgt_point_count; ++j) unused_tgt_point_flag[j] = 1;
  }

  // sort used target points to the beginning of the array
  yac_flag_sort_size_t(
    tgt_points, unused_tgt_point_flag, num_unique_result_tgt_points);
  free(unused_tgt_point_flag);

  size_t * combined_result_src_points =
    xmalloc(combined_result_count * sizeof(*combined_result_src_points));
  double * combined_result_weights =
    xmalloc(combined_result_count * sizeof(*combined_result_weights));
  for (size_t i = 0; i < combined_result_count; ++i) {
    combined_result_src_points[i] = combined_result[i].src_point.local;
    combined_result_weights[i] = combined_result[i].weight;
  }
  free(combined_result);

  struct remote_point * srcs =
    yac_interp_grid_get_src_remote_points(
      interp_grid, 0, combined_result_src_points, combined_result_count);
  struct remote_points tgts = {
    .data =
      yac_interp_grid_get_tgt_remote_points(
        interp_grid, unique_result_tgt_points, num_unique_result_tgt_points),
    .count = num_unique_result_tgt_points};
  free(unique_result_tgt_points);

  // store results
  yac_interp_weights_add_wsum(
    weights, &tgts, num_src_per_tgt, srcs, combined_result_weights);

  // cleanup
  free(combined_result_src_points);
  free(combined_result_weights);
  free(tgts.data);
  free(srcs);
  free(num_src_per_tgt);

  return num_unique_result_tgt_points;
}

static struct yac_spmap_cell_area_config * yac_spmap_cell_area_config_copy(
  struct yac_spmap_cell_area_config const * cell_area_config,
  char const * desc) {

  if (cell_area_config == NULL) cell_area_config = &cell_area_config_default;

  struct yac_spmap_cell_area_config * copy;

  switch (cell_area_config->type) {
    YAC_UNREACHABLE_DEFAULT_F(
      "ERROR(yac_spmap_cell_area_config_copy): "
      "invalid %s cell area provider type", desc);
    case(YAC_INTERP_SPMAP_CELL_AREA_YAC): {
      copy =
        yac_spmap_cell_area_config_yac_new(cell_area_config->yac.sphere_radius);
      break;
    }
    case(YAC_INTERP_SPMAP_CELL_AREA_FILE): {
      copy =
        yac_spmap_cell_area_config_file_new(
          cell_area_config->file_config.filename,
          cell_area_config->file_config.varname,
          cell_area_config->file_config.min_global_id);
      break;
    }
  }

  return copy;
}

struct yac_interp_spmap_config * yac_interp_spmap_config_copy(
  struct yac_interp_spmap_config const * spmap_config) {

  if (spmap_config == NULL) spmap_config = &spmap_config_default;

  return
    yac_interp_spmap_config_new(
      spmap_config->basic.spread_distance,
      spmap_config->basic.max_search_distance,
      spmap_config->basic.weight_type,
      &spmap_config->scale_config);
}

struct yac_spmap_overwrite_config * yac_spmap_overwrite_config_copy(
  struct yac_spmap_overwrite_config const * overwrite_config) {

  if (overwrite_config == NULL) overwrite_config = &overwrite_config_default;

  struct yac_spmap_overwrite_config * copy = xmalloc(1 * sizeof(*copy));

  copy->src_point_selection =
    yac_point_selection_copy(overwrite_config->src_point_selection);
  copy->config = overwrite_config->config;

  return copy;
}

struct yac_spmap_overwrite_config ** yac_spmap_overwrite_configs_copy(
  struct yac_spmap_overwrite_config const * const * overwrite_configs) {

  size_t overwrite_config_count = 0;

  for (;(overwrite_configs != NULL) &&
        (overwrite_configs[overwrite_config_count] != NULL);
       ++overwrite_config_count);

  struct yac_spmap_overwrite_config ** copy =
    (overwrite_config_count > 0)?
      xcalloc(overwrite_config_count + 1, sizeof(*copy)):NULL;

  for (size_t i = 0; i < overwrite_config_count; ++i)
    copy[i] = yac_spmap_overwrite_config_copy(overwrite_configs[i]);

  return copy;
}

struct interp_method * yac_interp_method_spmap_new(
  struct yac_interp_spmap_config const * default_config,
  struct yac_spmap_overwrite_config const * const * overwrite_configs) {

  struct interp_method_spmap * method = xmalloc(1 * sizeof(*method));

  method->vtable = &interp_method_spmap_vtable;
  struct yac_interp_spmap_config * default_config_copy =
    yac_interp_spmap_config_copy(default_config);
  method->config.default_config = *default_config_copy;
  free(default_config_copy);
  method->config.overwrite_configs =
    yac_spmap_overwrite_configs_copy(overwrite_configs);

  return (struct interp_method*)method;
}

struct yac_spmap_cell_area_config * yac_spmap_cell_area_config_yac_new(
  double sphere_radius) {

  YAC_ASSERT_F(
    sphere_radius > 0.0,
    "ERROR(yac_spmap_cell_area_config_yac_new): "
    "invalid sphere_radius %lf (has to be >= 0.0)", sphere_radius);

  struct yac_spmap_cell_area_config * cell_area_config =
    xmalloc(1 * sizeof(*cell_area_config));

  cell_area_config->type = YAC_INTERP_SPMAP_CELL_AREA_YAC;
  cell_area_config->yac.sphere_radius = sphere_radius;

  return cell_area_config;
}

struct yac_spmap_cell_area_config * yac_spmap_cell_area_config_file_new(
  char const * filename, char const * varname, yac_int min_global_id) {

  YAC_ASSERT(
    (filename != NULL) && (strlen(filename) > 0),
    "ERROR(yac_spmap_cell_area_config_file_new): invalid filename for areas");
  YAC_ASSERT(
    (varname != NULL) && (strlen(varname) > 0),
    "ERROR(yac_spmap_cell_area_config_file_new): invalid varname for areas");
  YAC_ASSERT_F(
    (min_global_id >= INT_MIN) && (min_global_id <= INT_MAX),
    "ERROR(yac_spmap_cell_area_config_file_new): min_global_id %" YAC_INT_FMT
    " cannot be represented as int",
    min_global_id);

  struct yac_spmap_cell_area_config * cell_area_config =
    xmalloc(1 * sizeof(*cell_area_config));

  cell_area_config->type = YAC_INTERP_SPMAP_CELL_AREA_FILE;
  cell_area_config->file_config.filename = xstrdup(filename);
  cell_area_config->file_config.varname = xstrdup(varname);
  cell_area_config->file_config.min_global_id = (int)min_global_id;

  return cell_area_config;
}

struct yac_spmap_cell_area_config * yac_spmap_cell_area_config_file_new_f2c(
  char const * filename, char const * varname, int min_global_id) {

  YAC_ASSERT_F(
    (min_global_id >= YAC_INT_MIN) && (min_global_id <= YAC_INT_MAX),
    "ERROR(yac_spmap_cell_area_config_file_new_f2c): "
    "min_global_id %d is outside of the valid range "
    "(%" YAC_INT_FMT " <= min_global_id <= %" YAC_INT_FMT ")",
    min_global_id, YAC_INT_MIN, YAC_INT_MAX);

  return
    yac_spmap_cell_area_config_file_new(
      filename, varname, (yac_int)min_global_id);
}

void yac_spmap_cell_area_config_delete(
  struct yac_spmap_cell_area_config * cell_area_config) {

  if ((cell_area_config != &cell_area_config_default) &&
      (cell_area_config != NULL)) {

    switch(cell_area_config->type) {
      YAC_UNREACHABLE_DEFAULT(
        "ERROR(yac_spmap_cell_area_config_delete): "
        "invalid cell area configuration type");
      case(YAC_INTERP_SPMAP_CELL_AREA_YAC):
        // nothing to be done
        break;
      case(YAC_INTERP_SPMAP_CELL_AREA_FILE): {
        free((void*)cell_area_config->file_config.filename);
        free((void*)cell_area_config->file_config.varname);
        break;
      }
    }
    free(cell_area_config);
  }
}

enum yac_interp_spmap_cell_area_provider yac_spmap_cell_area_config_get_type(
  struct yac_spmap_cell_area_config const * cell_area_config) {

  if (cell_area_config == NULL) cell_area_config = &cell_area_config_default;

  return cell_area_config->type;
}

double yac_spmap_cell_area_config_get_sphere_radius(
  struct yac_spmap_cell_area_config const * cell_area_config) {

  if (cell_area_config == NULL) cell_area_config = &cell_area_config_default;

  YAC_ASSERT_F(
    cell_area_config->type == YAC_INTERP_SPMAP_CELL_AREA_YAC,
    "ERROR(yac_spmap_cell_area_config_get_sphere_radius): "
    "invalid cell area configuration type %d "
    "(has to be YAC_INTERP_SPMAP_CELL_AREA_YAC)", (int)cell_area_config->type);

  return cell_area_config->yac.sphere_radius;
}

char const * yac_spmap_cell_area_config_get_filename(
  struct yac_spmap_cell_area_config const * cell_area_config) {

  if (cell_area_config == NULL) cell_area_config = &cell_area_config_default;

  YAC_ASSERT_F(
    cell_area_config->type == YAC_INTERP_SPMAP_CELL_AREA_FILE,
    "ERROR(yac_spmap_cell_area_config_get_filename): "
    "invalid cell area configuration type %d "
    "(has to be YAC_INTERP_SPMAP_CELL_AREA_FILE)", (int)cell_area_config->type);

  return cell_area_config->file_config.filename;
}

char const * yac_spmap_cell_area_config_get_varname(
  struct yac_spmap_cell_area_config const * cell_area_config) {

  if (cell_area_config == NULL) cell_area_config = &cell_area_config_default;

  YAC_ASSERT_F(
    cell_area_config->type == YAC_INTERP_SPMAP_CELL_AREA_FILE,
    "ERROR(yac_spmap_cell_area_config_get_varname): "
    "invalid cell area configuration type %d "
    "(has to be YAC_INTERP_SPMAP_CELL_AREA_FILE)", (int)cell_area_config->type);

  return cell_area_config->file_config.varname;
}

yac_int yac_spmap_cell_area_config_get_min_global_id(
  struct yac_spmap_cell_area_config const * cell_area_config) {

  if (cell_area_config == NULL) cell_area_config = &cell_area_config_default;

  YAC_ASSERT_F(
    cell_area_config->type == YAC_INTERP_SPMAP_CELL_AREA_FILE,
    "ERROR(yac_spmap_cell_area_config_get_min_global_id): "
    "invalid cell area configuration type %d "
    "(has to be YAC_INTERP_SPMAP_CELL_AREA_FILE)", (int)cell_area_config->type);

  YAC_ASSERT_F(
    (cell_area_config->file_config.min_global_id >= YAC_INT_MIN) &&
    (cell_area_config->file_config.min_global_id <= YAC_INT_MAX),
    "ERROR(yac_spmap_cell_area_config_get_min_global_id): "
    "min_global_id %d is outside of yac_int range "
    "(%" YAC_INT_FMT " <= min_global_id <= %" YAC_INT_FMT ")",
    cell_area_config->file_config.min_global_id,
    YAC_INT_MIN, YAC_INT_MAX);

  return (yac_int)cell_area_config->file_config.min_global_id;
}

struct yac_spmap_scale_config * yac_spmap_scale_config_new(
  enum yac_interp_spmap_scale_type scale_type,
  struct yac_spmap_cell_area_config const * source_cell_area_config,
  struct yac_spmap_cell_area_config const * target_cell_area_config) {

  struct yac_spmap_scale_config * scale_config =
    xmalloc(1 * sizeof(*scale_config));

  YAC_ASSERT_F(
    (scale_type == YAC_INTERP_SPMAP_NONE) ||
    (scale_type == YAC_INTERP_SPMAP_SRCAREA) ||
    (scale_type == YAC_INTERP_SPMAP_INVTGTAREA) ||
    (scale_type == YAC_INTERP_SPMAP_FRACAREA),
    "ERROR(yac_spmap_scale_config_new): "
    "invalid scale configuration type (%d)", (int)scale_type);

  scale_config->type = scale_type;
  scale_config->src =
    yac_spmap_cell_area_config_copy(source_cell_area_config, "source");
  scale_config->tgt =
    yac_spmap_cell_area_config_copy(target_cell_area_config, "target");

  return scale_config;
}

struct yac_spmap_scale_config * yac_spmap_scale_config_new_f2c(
  int scale_type,
  struct yac_spmap_cell_area_config * source_cell_area_config,
  struct yac_spmap_cell_area_config * target_cell_area_config) {

  YAC_ASSERT_F(
    (scale_type == YAC_INTERP_SPMAP_NONE) ||
    (scale_type == YAC_INTERP_SPMAP_SRCAREA) ||
    (scale_type == YAC_INTERP_SPMAP_INVTGTAREA) ||
    (scale_type == YAC_INTERP_SPMAP_FRACAREA),
    "ERROR(yac_spmap_scale_config_new_f2c): "
    "invalid scale configuration type (%d)", scale_type);

  return
    yac_spmap_scale_config_new(
      (enum yac_interp_spmap_scale_type)scale_type,
      source_cell_area_config, target_cell_area_config);
}

void yac_spmap_scale_config_delete(
  struct yac_spmap_scale_config * scale_config) {

  if ((scale_config != &spmap_scale_config_default) &&
      (scale_config != NULL)) {
    yac_spmap_cell_area_config_delete(scale_config->src);
    yac_spmap_cell_area_config_delete(scale_config->tgt);
    free(scale_config);
  }
}

enum yac_interp_spmap_scale_type yac_spmap_scale_config_get_type(
  struct yac_spmap_scale_config const * scale_config) {

  if (scale_config == NULL) scale_config = &spmap_scale_config_default;

  return scale_config->type;
}

struct yac_spmap_cell_area_config const *
  yac_spmap_scale_config_get_src_cell_area_config(
    struct yac_spmap_scale_config const * scale_config) {

  if (scale_config == NULL) scale_config = &spmap_scale_config_default;

  return scale_config->src;
}

struct yac_spmap_cell_area_config const *
  yac_spmap_scale_config_get_tgt_cell_area_config(
    struct yac_spmap_scale_config const * scale_config) {

  if (scale_config == NULL) scale_config = &spmap_scale_config_default;

  return scale_config->tgt;
}

struct yac_interp_spmap_config * yac_interp_spmap_config_new(
  double spread_distance, double max_search_distance,
  enum yac_interp_spmap_weight_type weight_type,
  struct yac_spmap_scale_config const * scale_config) {

  struct yac_interp_spmap_config * spmap_config =
    xmalloc(1 * sizeof(*spmap_config));

  YAC_ASSERT_F(
    (spread_distance >= 0.0) && (spread_distance <= M_PI_2),
    "ERROR(yac_interp_spmap_config_new): invalid spread_distance "
    "(has to be >= 0 and <= PI/2 (%lf)", spread_distance);

  YAC_ASSERT_F(
    (max_search_distance >= 0.0) && (max_search_distance <= M_PI),
    "ERROR(yac_interp_spmap_config_new): invalid max_search_distance "
    "(has to be >= 0 and <= PI (%lf)", max_search_distance);

  YAC_ASSERT_F(
    (weight_type == YAC_INTERP_SPMAP_AVG) ||
    (weight_type == YAC_INTERP_SPMAP_DIST),
    "ERROR(yac_interp_spmap_config_new): invalid weight type (%d)",
    (int)weight_type);

  spmap_config->basic.spread_distance = spread_distance;
  spmap_config->basic.max_search_distance = max_search_distance;
  spmap_config->basic.weight_type = weight_type;
  if (scale_config == NULL) scale_config = &spmap_scale_config_default;
  spmap_config->scale_config.type = scale_config->type;
  spmap_config->scale_config.src =
    yac_spmap_cell_area_config_copy(scale_config->src, "source");
  spmap_config->scale_config.tgt =
    yac_spmap_cell_area_config_copy(scale_config->tgt, "target");

  return spmap_config;
}

struct yac_interp_spmap_config * yac_interp_spmap_config_new_f2c(
  double spread_distance, double max_search_distance,
  int weight_type, struct yac_spmap_scale_config * scale_config) {

  YAC_ASSERT_F(
    (weight_type == YAC_INTERP_SPMAP_AVG) ||
    (weight_type == YAC_INTERP_SPMAP_DIST),
    "ERROR(yac_interp_spmap_config_new_f2c): invalid weight type (%d)",
    weight_type);

  return
    yac_interp_spmap_config_new(
      spread_distance, max_search_distance,
      (enum yac_interp_spmap_weight_type)weight_type, scale_config);
}

void yac_interp_spmap_config_delete(
  struct yac_interp_spmap_config * config) {

  if ((config != &spmap_config_default) && (config != NULL)) {
    yac_spmap_cell_area_config_delete(config->scale_config.src);
    yac_spmap_cell_area_config_delete(config->scale_config.tgt);
    free(config);
  }
}

double yac_interp_spmap_config_get_spread_distance(
  struct yac_interp_spmap_config const * spmap_config) {

  if (spmap_config == NULL) spmap_config = &spmap_config_default;

  return spmap_config->basic.spread_distance;
}

double yac_interp_spmap_config_get_max_search_distance(
  struct yac_interp_spmap_config const * spmap_config) {

  if (spmap_config == NULL) spmap_config = &spmap_config_default;

  return spmap_config->basic.max_search_distance;
}

enum yac_interp_spmap_weight_type yac_interp_spmap_config_get_weight_type(
  struct yac_interp_spmap_config const * spmap_config) {

  if (spmap_config == NULL) spmap_config = &spmap_config_default;

  return spmap_config->basic.weight_type;
}

struct yac_spmap_scale_config const * yac_interp_spmap_config_get_scale_config(
  struct yac_interp_spmap_config const * spmap_config) {

  if (spmap_config == NULL) spmap_config = &spmap_config_default;

  return &spmap_config->scale_config;
}

struct yac_spmap_overwrite_config * yac_spmap_overwrite_config_new(
  struct yac_point_selection const * src_point_selection,
  struct yac_interp_spmap_config const * config) {

  struct yac_spmap_overwrite_config * overwrite_config =
    xmalloc(1 * sizeof(*overwrite_config));

  if (config == NULL) config = &spmap_config_default;

  overwrite_config->src_point_selection =
    yac_point_selection_copy(src_point_selection);
  overwrite_config->config = config->basic;

  return overwrite_config;
}

void yac_spmap_overwrite_config_delete(
  struct yac_spmap_overwrite_config * overwrite_config) {

  if ((overwrite_config != &overwrite_config_default) &&
      (overwrite_config != NULL)) {
    yac_point_selection_delete(overwrite_config->src_point_selection);
    free(overwrite_config);
  }
}

void yac_spmap_overwrite_configs_delete(
  struct yac_spmap_overwrite_config ** overwrite_configs) {

  for (size_t i = 0;
        (overwrite_configs != NULL) && (overwrite_configs[i] != NULL); ++i)
    yac_spmap_overwrite_config_delete(overwrite_configs[i]);
  free(overwrite_configs);
}

struct yac_point_selection const *
  yac_spmap_overwrite_config_get_src_point_selection(
    struct yac_spmap_overwrite_config const * overwrite_config) {

  if (overwrite_config == NULL) overwrite_config = &overwrite_config_default;

  return overwrite_config->src_point_selection;
}

struct yac_interp_spmap_config const *
  yac_spmap_overwrite_config_get_spmap_config(
    struct yac_spmap_overwrite_config const * overwrite_config) {

  if (overwrite_config == NULL) overwrite_config = &overwrite_config_default;

  static struct yac_interp_spmap_config config;
  config.basic = overwrite_config->config;
  config.scale_config = spmap_scale_config_default;
  return &config;
}

static int yac_interp_spmap_basic_config_compare(
  struct yac_interp_spmap_basic_config const * a,
  struct yac_interp_spmap_basic_config const * b) {

  if (fabs(a->spread_distance - b->spread_distance) > yac_angle_tol)
    return (a->spread_distance > b->spread_distance) -
           (a->spread_distance < b->spread_distance);
  if (fabs(a->max_search_distance - b->max_search_distance) > yac_angle_tol)
    return (a->max_search_distance > b->max_search_distance) -
           (a->max_search_distance < b->max_search_distance);
  if (a->weight_type != b->weight_type)
    return
      (a->weight_type > b->weight_type) -
      (a->weight_type < b->weight_type);

  return 0;
}

static void delete_spmap(struct interp_method * method) {

  struct interp_method_spmap * method_spmap =
    (struct interp_method_spmap*)(method);

  yac_spmap_cell_area_config_delete(
    method_spmap->config.default_config.scale_config.src);
  yac_spmap_cell_area_config_delete(
    method_spmap->config.default_config.scale_config.tgt);
  yac_spmap_overwrite_configs_delete(method_spmap->config.overwrite_configs);

  free(method);
}

static int yac_spmap_cell_area_config_compare(
  struct yac_spmap_cell_area_config const * a,
  struct yac_spmap_cell_area_config const * b) {

  if (a == NULL) a = &cell_area_config_default;
  if (b == NULL) b = &cell_area_config_default;

  int ret;
  if ((ret = ((int)(a->type) > (int)(b->type)) -
             ((int)(a->type) < (int)(b->type))))
    return ret;

  switch (a->type) {
    default:
    case (YAC_INTERP_SPMAP_CELL_AREA_YAC): {
      return
        ((int)(a->yac.sphere_radius) > (int)(b->yac.sphere_radius)) -
        ((int)(a->yac.sphere_radius) < (int)(b->yac.sphere_radius));
    }
    case (YAC_INTERP_SPMAP_CELL_AREA_FILE): {
      if ((ret = strcmp(a->file_config.filename, b->file_config.filename)))
        return ret;
      if ((ret = strcmp(a->file_config.varname, b->file_config.varname)))
        return ret;
      return
        (a->file_config.min_global_id > b->file_config.min_global_id) -
        (a->file_config.min_global_id < b->file_config.min_global_id);
    }
  }
}

int yac_spmap_scale_config_compare(
  struct yac_spmap_scale_config const * a,
  struct yac_spmap_scale_config const * b) {

  int ret;
  if ((ret = ((int)(a->type) > (int)(b->type)) -
             ((int)(a->type) < (int)(b->type))))
    return ret;
  if ((ret = yac_spmap_cell_area_config_compare(a->src, b->src))) return ret;
  if ((ret = yac_spmap_cell_area_config_compare(a->tgt, b->tgt))) return ret;
  return 0;
}

int yac_interp_spmap_config_compare(
  struct yac_interp_spmap_config const * a,
  struct yac_interp_spmap_config const * b) {
  int ret = yac_interp_spmap_basic_config_compare(&a->basic, &b->basic);
  if (ret) return ret;
  return yac_spmap_scale_config_compare(&a->scale_config, &b->scale_config);
}

int yac_spmap_overwrite_config_compare(
  struct yac_spmap_overwrite_config const * a,
  struct yac_spmap_overwrite_config const * b) {

  int ret =
    yac_point_selection_compare(a->src_point_selection, b->src_point_selection);
  if (ret) return ret;

  return yac_interp_spmap_basic_config_compare(&a->config, &b->config);
}

static size_t yac_spmap_cell_area_config_get_pack_size(
  struct yac_spmap_cell_area_config const * cell_area_config, MPI_Comm comm) {

  int int_pack_size, dbl_pack_size;
  yac_mpi_call(MPI_Pack_size(1, MPI_INT, comm, &int_pack_size), comm);
  yac_mpi_call(MPI_Pack_size(1, MPI_DOUBLE, comm, &dbl_pack_size), comm);

  size_t pack_size = (size_t)int_pack_size;  // cell_area_provider

  if (cell_area_config == NULL) cell_area_config = &cell_area_config_default;

  switch (cell_area_config->type) {
    YAC_UNREACHABLE_DEFAULT(
      "ERROR(yac_spmap_cell_area_config_get_pack_size): "
      "invalid cell area provider type");
    case (YAC_INTERP_SPMAP_CELL_AREA_YAC): {
      pack_size += (size_t)dbl_pack_size; // sphere_radius
      break;
    }
    case (YAC_INTERP_SPMAP_CELL_AREA_FILE): {
      pack_size +=
        yac_string_get_pack_size(
          "yac_spmap_cell_area_config_get_pack_size",
          cell_area_config->file_config.filename, comm, 0) + // filename
        yac_string_get_pack_size(
          "yac_spmap_cell_area_config_get_pack_size",
          cell_area_config->file_config.varname, comm, 0) +  // varname
        int_pack_size;                                       // min_global_id
      break;
    }
  }

  return pack_size;
}

size_t yac_spmap_scale_config_get_pack_size(
  struct yac_spmap_scale_config const * scale_config, MPI_Comm comm) {

  int int_pack_size;
  yac_mpi_call(MPI_Pack_size(1, MPI_INT, comm, &int_pack_size), comm);

  return (size_t)int_pack_size + // type
         yac_spmap_cell_area_config_get_pack_size(scale_config->src, comm) +
         yac_spmap_cell_area_config_get_pack_size(scale_config->tgt, comm);
}

size_t yac_interp_spmap_config_get_pack_size(
  struct yac_interp_spmap_config const * spmap_config, MPI_Comm comm) {

  int int_pack_size, dbl_pack_size;
  yac_mpi_call(MPI_Pack_size(1, MPI_INT, comm, &int_pack_size), comm);
  yac_mpi_call(MPI_Pack_size(1, MPI_DOUBLE, comm, &dbl_pack_size), comm);

  return (size_t)dbl_pack_size + // spread_distance
         (size_t)dbl_pack_size + // max_search_distance
         (size_t)int_pack_size + // weight_type
         yac_spmap_scale_config_get_pack_size(
          &spmap_config->scale_config, comm);
}

size_t yac_spmap_overwrite_config_get_pack_size(
  struct yac_spmap_overwrite_config const * overwrite_config, MPI_Comm comm) {

  int int_pack_size, dbl_pack_size;
  yac_mpi_call(MPI_Pack_size(1, MPI_INT, comm, &int_pack_size), comm);
  yac_mpi_call(MPI_Pack_size(1, MPI_DOUBLE, comm, &dbl_pack_size), comm);

  return
    yac_point_selection_get_pack_size(
      overwrite_config->src_point_selection, comm) +
    (size_t)dbl_pack_size + // spread_distance
    (size_t)dbl_pack_size + // max_search_distance
    (size_t)int_pack_size;  // weight_type
}

size_t yac_spmap_overwrite_configs_get_pack_size(
  struct yac_spmap_overwrite_config const * const * overwrite_configs,
  MPI_Comm comm) {

  size_t over_write_configs_pack_size = 0;
  for (size_t i = 0;
       (overwrite_configs != NULL) && (overwrite_configs[i] != NULL); ++i)
    over_write_configs_pack_size +=
      yac_spmap_overwrite_config_get_pack_size(overwrite_configs[i], comm);

  int size_t_pack_size;
  yac_mpi_call(
    MPI_Pack_size(1, YAC_MPI_SIZE_T, comm, &size_t_pack_size), comm);

  return over_write_configs_pack_size +
         size_t_pack_size; // overwrite_config_count
}

static void yac_spmap_cell_area_config_pack(
  struct yac_spmap_cell_area_config const * cell_area_config,
  void * buffer, int buffer_size, int * position, MPI_Comm comm) {

  if (cell_area_config == NULL) cell_area_config = &cell_area_config_default;

  int type = (int)(cell_area_config->type);
  yac_mpi_call(
    MPI_Pack(&type, 1, MPI_INT, buffer, buffer_size, position, comm), comm);

  switch (cell_area_config->type) {
    YAC_UNREACHABLE_DEFAULT(
      "ERROR(yac_spmap_cell_area_config_pack): "
      "invalid cell area provider type");
    case(YAC_INTERP_SPMAP_CELL_AREA_YAC): {
      yac_mpi_call(
        MPI_Pack(
          &(cell_area_config->yac.sphere_radius), 1, MPI_DOUBLE,
          buffer, buffer_size, position, comm), comm);
      break;
    }
    case(YAC_INTERP_SPMAP_CELL_AREA_FILE): {
      yac_string_pack(
        "yac_spmap_cell_area_config_pack",
        cell_area_config->file_config.filename,
        buffer, buffer_size, position, comm, 1);
      yac_string_pack(
        "yac_spmap_cell_area_config_pack",
        cell_area_config->file_config.varname,
        buffer, buffer_size, position, comm, 1);
      yac_mpi_call(
        MPI_Pack(
          &cell_area_config->file_config.min_global_id, 1, MPI_INT,
          buffer, buffer_size, position, comm),
        comm);
      break;
    }
  }
}

void yac_spmap_scale_config_pack(
  struct yac_spmap_scale_config const * scale_config,
  void * buffer, int buffer_size, int * position, MPI_Comm comm) {

  int scale_type = (int)(scale_config->type);
  yac_mpi_call(
    MPI_Pack(
      &scale_type, 1, MPI_INT, buffer, buffer_size, position, comm),
    comm);
  yac_spmap_cell_area_config_pack(
    scale_config->src, buffer, buffer_size, position, comm);
  yac_spmap_cell_area_config_pack(
    scale_config->tgt, buffer, buffer_size, position, comm);
}

void yac_interp_spmap_config_pack(
  struct yac_interp_spmap_config const * spmap_config,
  void * buffer, int buffer_size, int * position, MPI_Comm comm) {

  yac_mpi_call(
    MPI_Pack(
      &(spmap_config->basic.spread_distance), 1, MPI_DOUBLE,
      buffer, buffer_size, position, comm), comm);
  yac_mpi_call(
    MPI_Pack(
      &(spmap_config->basic.max_search_distance), 1, MPI_DOUBLE,
      buffer, buffer_size, position, comm), comm);
  int weight_type = (int)(spmap_config->basic.weight_type);
  yac_mpi_call(
    MPI_Pack(
      &weight_type, 1, MPI_INT, buffer, buffer_size, position, comm),
    comm);
  yac_spmap_scale_config_pack(
    &spmap_config->scale_config, buffer, buffer_size, position, comm);
}

static void yac_spmap_overwrite_config_pack(
  struct yac_spmap_overwrite_config const * overwrite_config,
  void * buffer, int buffer_size, int * position, MPI_Comm comm) {

  yac_point_selection_pack(
    overwrite_config->src_point_selection,
    buffer, buffer_size, position, comm);

  yac_mpi_call(
    MPI_Pack(
      &(overwrite_config->config.spread_distance), 1, MPI_DOUBLE,
      buffer, buffer_size, position, comm), comm);
  yac_mpi_call(
    MPI_Pack(
      &(overwrite_config->config.max_search_distance), 1, MPI_DOUBLE,
      buffer, buffer_size, position, comm), comm);
  int weight_type = (int)(overwrite_config->config.weight_type);
  yac_mpi_call(
    MPI_Pack(
      &weight_type, 1, MPI_INT, buffer, buffer_size, position, comm),
    comm);
}

void yac_spmap_overwrite_configs_pack(
  struct yac_spmap_overwrite_config const * const * overwrite_configs,
  void * buffer, int buffer_size, int * position, MPI_Comm comm) {

  size_t overwrite_config_count = 0;
  for (; (overwrite_configs != NULL) &&
         (overwrite_configs[overwrite_config_count] != NULL);
       ++overwrite_config_count);

  yac_mpi_call(
    MPI_Pack(
      &overwrite_config_count, 1, YAC_MPI_SIZE_T, buffer, buffer_size,
      position, comm), comm);

  for (size_t i = 0; i < overwrite_config_count; ++i)
    yac_spmap_overwrite_config_pack(
      overwrite_configs[i], buffer, buffer_size, position, comm);
}

static void yac_spmap_cell_area_config_unpack(
  void * buffer, int buffer_size, int * position,
  struct yac_spmap_cell_area_config ** cell_area_config, MPI_Comm comm) {

  *cell_area_config = xmalloc(1 * sizeof(**cell_area_config));

  int cell_area_provider;
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position, &cell_area_provider, 1, MPI_INT, comm),
    comm);
  (*cell_area_config)->type =
    (enum yac_interp_spmap_cell_area_provider)cell_area_provider;

  switch ((*cell_area_config)->type) {
    YAC_UNREACHABLE_DEFAULT(
      "ERROR(yac_spmap_cell_area_config_unpack): "
      "invalid cell area provider type");
    case(YAC_INTERP_SPMAP_CELL_AREA_YAC): {
      yac_mpi_call(
        MPI_Unpack(
          buffer, buffer_size, position,
          &((*cell_area_config)->yac.sphere_radius), 1, MPI_DOUBLE, comm),
        comm);
      break;
    }
    case(YAC_INTERP_SPMAP_CELL_AREA_FILE): {
      (*cell_area_config)->file_config.filename =
        yac_string_unpack(buffer, buffer_size, position, comm);
      (*cell_area_config)->file_config.varname =
        yac_string_unpack(buffer, buffer_size, position, comm);
      int min_global_id;
      yac_mpi_call(
        MPI_Unpack(
          buffer, buffer_size, position, &min_global_id, 1, MPI_INT, comm),
        comm);
      (*cell_area_config)->file_config.min_global_id = min_global_id;
    }
  }
}

void yac_spmap_scale_config_unpack(
  void * buffer, int buffer_size, int * position,
  struct yac_spmap_scale_config * scale_config, MPI_Comm comm) {

  int scale_type;
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position, &scale_type, 1, MPI_INT, comm),
    comm);
  scale_config->type =
    (enum yac_interp_spmap_scale_type)scale_type;
  yac_spmap_cell_area_config_unpack(
    buffer, buffer_size, position, &(scale_config->src), comm);
  yac_spmap_cell_area_config_unpack(
    buffer, buffer_size, position, &(scale_config->tgt), comm);
}

void yac_interp_spmap_config_unpack(
  void * buffer, int buffer_size, int * position,
  struct yac_interp_spmap_config ** spmap_config, MPI_Comm comm) {

  *spmap_config = xmalloc(1 * sizeof(**spmap_config));
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position,
      &((*spmap_config)->basic.spread_distance), 1, MPI_DOUBLE, comm), comm);
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position,
      &((*spmap_config)->basic.max_search_distance), 1, MPI_DOUBLE, comm),
    comm);
  int weight_type;
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position, &weight_type, 1, MPI_INT, comm),
    comm);
  (*spmap_config)->basic.weight_type =
    (enum yac_interp_spmap_weight_type)weight_type;
  yac_spmap_scale_config_unpack(
    buffer, buffer_size, position,
    &((*spmap_config)->scale_config), comm);
}

static struct yac_spmap_overwrite_config * yac_spmap_overwrite_config_unpack(
  void * buffer, int buffer_size, int * position, MPI_Comm comm) {

  struct yac_spmap_overwrite_config * overwrite_config =
    xmalloc(1 * sizeof(*overwrite_config));

  overwrite_config->src_point_selection =
    yac_point_selection_unpack(buffer, buffer_size, position, comm);
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position,
      &(overwrite_config->config.spread_distance), 1, MPI_DOUBLE, comm),
    comm);
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position,
      &(overwrite_config->config.max_search_distance), 1, MPI_DOUBLE, comm),
    comm);
  int weight_type;
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position, &weight_type, 1, MPI_INT, comm),
    comm);
  overwrite_config->config.weight_type =
    (enum yac_interp_spmap_weight_type)weight_type;

  return overwrite_config;
}

void yac_spmap_overwrite_configs_unpack(
  void * buffer, int buffer_size, int * position,
  struct yac_spmap_overwrite_config *** overwrite_configs, MPI_Comm comm) {

  size_t overwrite_config_count;
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position, &overwrite_config_count, 1,
      YAC_MPI_SIZE_T, comm), comm);

  *overwrite_configs =
    (overwrite_config_count > 0)?
      xcalloc(overwrite_config_count + 1, sizeof(**overwrite_configs)):NULL;

  for (size_t i = 0; i < overwrite_config_count; ++i)
    (*overwrite_configs)[i] =
      yac_spmap_overwrite_config_unpack(buffer, buffer_size, position, comm);
}

// --- Modular config struct and vtable for SPMAP method ---

struct yac_interp_method_config_spmap {

  // vtable containing function pointers for method-specific config operations
  struct yac_interp_method_config_vtable const *vtable;

  // main config struct containing all parameters
  // (including default config parameters)
  struct interp_method_spmap_config config_spmap;
};

static size_t get_overwrite_config_count(
  struct yac_spmap_overwrite_config const * const *overwrite_configs) {
  size_t count = 0;
  for (; (overwrite_configs != NULL) && (overwrite_configs[count] != NULL);
       ++count)
    ;
  return count;
}

static struct yac_param *
spmap_cell_area_config_build_subparam(
  struct yac_spmap_cell_area_config *cell_area_config) {

  if (cell_area_config == NULL) return NULL;

  enum {
    SPHERE_RADIUS_HAS_DEFAULT = 1,
    SPHERE_RADIUS_IS_DEFINED = 1,
    SPHERE_RADIUS_ALLOW_NAN = 0,
    SPHERE_RADIUS_ALLOW_INF = 0,
    FILENAME_HAS_DEFAULT = 0,
    FILENAME_ALLOW_NULL = 0,
    FILENAME_ALLOW_EMPTY = 0,
    VARNAME_HAS_DEFAULT = 0,
    VARNAME_ALLOW_NULL = 0,
    VARNAME_ALLOW_EMPTY = 0,
    MIN_GLOBAL_ID_HAS_DEFAULT = 1,
    MIN_GLOBAL_ID_IS_DEFINED = 1,
  };

  struct yac_param * param = NULL;

  switch (cell_area_config->type) {
    YAC_UNREACHABLE_DEFAULT(
      "ERROR(spmap_cell_area_config_build_subparam): "
      "invalid cell area provider type");
    case(YAC_INTERP_SPMAP_CELL_AREA_YAC): {
      double const min_sphere_radius = 1e-9;
      double const max_sphere_radius = DBL_MAX;
      struct yac_param *sphere_radius_param =
        yac_param_dble_new(
          "sphere_radius",
          &cell_area_config->yac.sphere_radius,
          YAC_INTERP_SPMAP_SPHERE_RADIUS_DEFAULT,
          min_sphere_radius, max_sphere_radius,
          SPHERE_RADIUS_ALLOW_NAN, SPHERE_RADIUS_ALLOW_INF,
          SPHERE_RADIUS_HAS_DEFAULT, SPHERE_RADIUS_IS_DEFINED);
      struct yac_param *yac_param_array[] = {
        sphere_radius_param,
      };
      param =
        yac_param_struct_new(
          "yac", yac_param_array,
          sizeof(yac_param_array) / sizeof(yac_param_array[0]));
      break;
    }
    case(YAC_INTERP_SPMAP_CELL_AREA_FILE): {
      struct yac_param *filename_param =
        yac_param_str_new(
          "filename",
          (char **)&cell_area_config->file_config.filename,
          YAC_INTERP_SPMAP_FILENAME_DEFAULT,
          FILENAME_ALLOW_NULL, FILENAME_ALLOW_EMPTY,
          YAC_MAX_FILE_NAME_LENGTH,
          FILENAME_HAS_DEFAULT,
          (cell_area_config->file_config.filename !=
           YAC_INTERP_SPMAP_FILENAME_DEFAULT));
      struct yac_param *varname_param =
        yac_param_str_new(
          "varname",
          (char **)&cell_area_config->file_config.varname,
          YAC_INTERP_SPMAP_VARNAME_DEFAULT,
          VARNAME_ALLOW_NULL, VARNAME_ALLOW_EMPTY,
          128,
          VARNAME_HAS_DEFAULT,
          (cell_area_config->file_config.varname !=
           YAC_INTERP_SPMAP_VARNAME_DEFAULT));
      int const min_global_id_min = -INT_MAX;
      int const min_global_id_max = INT_MAX;
      struct yac_param *min_global_id_param =
        yac_param_int_new(
          "min_global_id",
          &cell_area_config->file_config.min_global_id,
          YAC_INTERP_SPMAP_MIN_GLOBAL_ID_DEFAULT,
          min_global_id_min, min_global_id_max,
          MIN_GLOBAL_ID_HAS_DEFAULT, MIN_GLOBAL_ID_IS_DEFINED);
      struct yac_param *file_param_array[] = {
        filename_param,
        varname_param,
        min_global_id_param,
      };
      param =
        yac_param_struct_new(
          "file", file_param_array,
          sizeof(file_param_array) / sizeof(file_param_array[0]));
      break;
    }
  }
  return param;
}

/**
 * Factory function for cell area config object of SPMAP method.
 */
static int spmap_cell_area_config_factory(
  char const *name, void **obj,
  struct yac_param **param,
  int *is_default) {

  YAC_ASSERT(
    obj,
    "ERROR(spmap_cell_area_config_factory): "
    "missing SPMAP cell area config object");
  YAC_ASSERT(
    param,
    "ERROR(spmap_cell_area_config_factory): param is NULL");
  YAC_ASSERT(
    is_default,
    "ERROR(spmap_cell_area_config_factory): is_default is NULL");

  *param = NULL;
  *is_default = 0;

  struct yac_spmap_cell_area_config **cell_area_config_ptr =
    (struct yac_spmap_cell_area_config **)(obj);

  YAC_ASSERT(
    *cell_area_config_ptr == NULL,
    "ERROR(spmap_cell_area_config_factory): "
    "SPMAP cell area config object is already defined");

  struct yac_spmap_cell_area_config *cell_area_config = NULL;

  DEF_NAME_TYPE_PAIRS(
    type_table,
    DEF_NAME_TYPE_PAIR(yac, YAC_INTERP_SPMAP_CELL_AREA_YAC),
    DEF_NAME_TYPE_PAIR(YAC, YAC_INTERP_SPMAP_CELL_AREA_YAC),
    DEF_NAME_TYPE_PAIR(file, YAC_INTERP_SPMAP_CELL_AREA_FILE),
    DEF_NAME_TYPE_PAIR(FILE, YAC_INTERP_SPMAP_CELL_AREA_FILE),
    DEF_NAME_TYPE_PAIR(user_file, YAC_INTERP_SPMAP_CELL_AREA_FILE),
    DEF_NAME_TYPE_PAIR(area_file, YAC_INTERP_SPMAP_CELL_AREA_FILE))

  // Default to YAC type if name is NULL (e.g. for default config construction).
  int type =
    (name == NULL)
      ? (int)YAC_INTERP_SPMAP_CELL_AREA_YAC
      : yac_name_type_pair_get_type(type_table, type_table_size, name);

  switch (type) {
    case YAC_INTERP_SPMAP_CELL_AREA_YAC: {

      cell_area_config = xmalloc(1 * sizeof(*cell_area_config));

      // set type
      cell_area_config->type = YAC_INTERP_SPMAP_CELL_AREA_YAC;

      // set default values
      cell_area_config->yac.sphere_radius =
        YAC_INTERP_SPMAP_SPHERE_RADIUS_DEFAULT;

      break;
    }
    case YAC_INTERP_SPMAP_CELL_AREA_FILE: {

      cell_area_config = xmalloc(1 * sizeof(*cell_area_config));

      // set type
      cell_area_config->type = YAC_INTERP_SPMAP_CELL_AREA_FILE;

      // set default values
      cell_area_config->file_config.filename =
        YAC_INTERP_SPMAP_FILENAME_DEFAULT;
      cell_area_config->file_config.varname =
        YAC_INTERP_SPMAP_VARNAME_DEFAULT;
      cell_area_config->file_config.min_global_id =
        YAC_INTERP_SPMAP_MIN_GLOBAL_ID_DEFAULT;

      break;
    }
    default:
      YAC_PARAM_ASSERT(
        0, "%s is not a valid cell area provider type", name);
      break;
  }

  *cell_area_config_ptr = cell_area_config;
  *is_default = type == YAC_INTERP_SPMAP_CELL_AREA_YAC;
  *param =
    spmap_cell_area_config_build_subparam(cell_area_config);

  return 0;
}

/* Populate the SPMAP config from an external yac_interp_spmap_config.
 * Used by the three constructors. */
static void yac_interp_method_config_spmap_init_from(
  struct interp_method_spmap_config *config_spmap,
  struct yac_interp_spmap_config const *ext) {

  if (ext == NULL) ext = &spmap_config_default;

  struct yac_spmap_scale_config const *ext_scale_config =
    &ext->scale_config;

  if (ext_scale_config->src != NULL) {
    config_spmap->default_config.scale_config.src =
      yac_spmap_cell_area_config_copy(ext_scale_config->src, "source");
  }
  if (ext_scale_config->tgt != NULL) {
    config_spmap->default_config.scale_config.tgt =
      yac_spmap_cell_area_config_copy(ext_scale_config->tgt, "target");
  }

  config_spmap->default_config.scale_config.type = ext_scale_config->type;
  config_spmap->default_config.basic.spread_distance =
    ext->basic.spread_distance;
  config_spmap->default_config.basic.max_search_distance =
    ext->basic.max_search_distance;
  config_spmap->default_config.basic.weight_type = ext->basic.weight_type;
}

static void config_spmap_delete(struct yac_interp_method_config *config) {
  struct yac_interp_method_config_spmap *config_spmap =
    (struct yac_interp_method_config_spmap *)config;
  yac_spmap_cell_area_config_delete(
    config_spmap->config_spmap.default_config.scale_config.src);
  yac_spmap_cell_area_config_delete(
    config_spmap->config_spmap.default_config.scale_config.tgt);
  yac_spmap_overwrite_configs_delete(
    (struct yac_spmap_overwrite_config **)
      config_spmap->config_spmap.overwrite_configs);
  free(config_spmap);
}

static struct yac_interp_method_config *config_spmap_copy(
  struct yac_interp_method_config const *config) {
  DEF_INTERP_METHOD_CONFIG_TYPE(spmap)

  struct yac_interp_method_config_spmap *copy = xmalloc(sizeof(*copy));
  copy->vtable = config_spmap->vtable;
  copy->config_spmap.default_config.scale_config.src =
    yac_spmap_cell_area_config_copy(
      config_spmap->config_spmap.default_config.scale_config.src, "source");
  copy->config_spmap.default_config.scale_config.tgt =
    yac_spmap_cell_area_config_copy(
      config_spmap->config_spmap.default_config.scale_config.tgt, "target");
  copy->config_spmap.default_config.scale_config.type =
    config_spmap->config_spmap.default_config.scale_config.type;
  copy->config_spmap.default_config.basic.spread_distance =
    config_spmap->config_spmap.default_config.basic.spread_distance;
  copy->config_spmap.default_config.basic.max_search_distance =
    config_spmap->config_spmap.default_config.basic.max_search_distance;
  copy->config_spmap.default_config.basic.weight_type =
    config_spmap->config_spmap.default_config.basic.weight_type;
  copy->config_spmap.overwrite_configs =
    yac_spmap_overwrite_configs_copy(
      (struct yac_spmap_overwrite_config const * const *)
        config_spmap->config_spmap.overwrite_configs);
  return (struct yac_interp_method_config *)copy;
}

static int config_spmap_compare(void const *a_, void const *b_) {
  DEF_INTERP_METHOD_CONFIG_COMPARE_TYPE(spmap)

  struct yac_interp_spmap_config a_default_config = {
    .basic = {
      .spread_distance = a->config_spmap.default_config.basic.spread_distance,
      .max_search_distance =
        a->config_spmap.default_config.basic.max_search_distance,
      .weight_type = a->config_spmap.default_config.basic.weight_type,
    },
    .scale_config = {
      .type = a->config_spmap.default_config.scale_config.type,
      .src = a->config_spmap.default_config.scale_config.src,
      .tgt = a->config_spmap.default_config.scale_config.tgt,
    },
  };
  struct yac_interp_spmap_config b_default_config = {
    .basic = {
      .spread_distance = b->config_spmap.default_config.basic.spread_distance,
      .max_search_distance =
        b->config_spmap.default_config.basic.max_search_distance,
      .weight_type = b->config_spmap.default_config.basic.weight_type,
    },
    .scale_config = {
      .type = b->config_spmap.default_config.scale_config.type,
      .src = b->config_spmap.default_config.scale_config.src,
      .tgt = b->config_spmap.default_config.scale_config.tgt,
    },
  };

  int ret =
    yac_interp_spmap_config_compare(&a_default_config, &b_default_config);
  if (ret) return ret;

  size_t a_count = get_overwrite_config_count(
    (struct yac_spmap_overwrite_config const * const *)
      a->config_spmap.overwrite_configs);
  size_t b_count = get_overwrite_config_count(
    (struct yac_spmap_overwrite_config const * const *)
      b->config_spmap.overwrite_configs);
  if (a_count != b_count) return (a_count > b_count) - (a_count < b_count);

  for (size_t i = 0; i < a_count; ++i) {
    ret = yac_point_selection_compare(
      a->config_spmap.overwrite_configs[i]->src_point_selection,
      b->config_spmap.overwrite_configs[i]->src_point_selection);
    if (ret) return ret;

    ret = yac_interp_spmap_basic_config_compare(
      &a->config_spmap.overwrite_configs[i]->config,
      &b->config_spmap.overwrite_configs[i]->config);
    if (ret) return ret;
  }

  return 0;
}

static size_t config_spmap_get_pack_size(
  struct yac_interp_method_config const *config, MPI_Comm comm) {
  DEF_INTERP_METHOD_CONFIG_TYPE(spmap)

  return
    yac_interp_spmap_config_get_pack_size(
      &config_spmap->config_spmap.default_config, comm) +
    yac_spmap_overwrite_configs_get_pack_size(
      (struct yac_spmap_overwrite_config const * const *)
        config_spmap->config_spmap.overwrite_configs,
      comm);
}

static void config_spmap_pack(
  struct yac_interp_method_config const *config,
  void *buffer, int buffer_size, int *position, MPI_Comm comm) {
  DEF_INTERP_METHOD_CONFIG_TYPE(spmap)

  yac_interp_spmap_config_pack(
    &config_spmap->config_spmap.default_config,
    buffer, buffer_size, position, comm);
  yac_spmap_overwrite_configs_pack(
    (struct yac_spmap_overwrite_config const * const *)
      config_spmap->config_spmap.overwrite_configs,
    buffer, buffer_size, position, comm);
}

static enum yac_interpolation_list config_spmap_get_type(void) {
  return YAC_SOURCE_TO_TARGET_MAP;
}

static struct interp_method *config_spmap_generate(
  struct yac_interp_method_config const *config) {
  DEF_INTERP_METHOD_CONFIG_TYPE(spmap)

  return yac_interp_method_spmap_new(
    &config_spmap->config_spmap.default_config,
    (struct yac_spmap_overwrite_config const * const *)
      config_spmap->config_spmap.overwrite_configs);
}

/**
 * Creates interpolation method configuration parameters for the basic
 * SPMAP config parameters.
 * Used by both the main SPMAP config and the overwrite config, which
 * share the same basic parameters.
 * @param spread_distance           pointer to the spread distance variable
 * @param max_search_distance       pointer to the max search distance variable
 * @param weight_type               pointer to the weight type variable
 * @param spread_distance_param     output pointer for the created spread
 *                                  distance parameter
 * @param max_search_distance_param output pointer for the created max search
 *                                  distance parameter
 * @param weighted_param            output pointer for the created weighted
 *                                  parameter
 */
static void spmap_create_basic_params(
  double * spread_distance,
  double * max_search_distance,
  enum yac_interp_spmap_weight_type * weight_type,
  struct yac_param ** spread_distance_param,
  struct yac_param ** max_search_distance_param,
  struct yac_param ** weighted_param) {

  enum {
    SPREAD_DISTANCE_HAS_DEFAULT = 1,
    SPREAD_DISTANCE_IS_DEFINED = 1,
    MAX_SEARCH_DISTANCE_HAS_DEFAULT = 1,
    MAX_SEARCH_DISTANCE_IS_DEFINED = 1,
    WEIGHTED_HAS_DEFAULT = 1,
    WEIGHTED_IS_DEFINED = 1,
  };

  double const min_spread_distance = 0.0;
  double const max_spread_distance = M_PI_2 - 0.000001;
  *spread_distance_param =
    yac_param_distance_new(
      "spread_distance",
      spread_distance,
      YAC_INTERP_SPMAP_SPREAD_DISTANCE_DEFAULT,
      min_spread_distance, max_spread_distance,
      SPREAD_DISTANCE_HAS_DEFAULT, SPREAD_DISTANCE_IS_DEFINED);

  double const min_max_search_distance = 0.0;
  double const max_max_search_distance = M_PI - 0.000001;
  *max_search_distance_param =
    yac_param_distance_new(
      "max_search_distance",
      max_search_distance,
      YAC_INTERP_SPMAP_MAX_SEARCH_DISTANCE_DEFAULT,
      min_max_search_distance, max_max_search_distance,
      MAX_SEARCH_DISTANCE_HAS_DEFAULT, MAX_SEARCH_DISTANCE_IS_DEFINED);

  DEF_NAME_TYPE_PAIRS(
    weighted_enum_table,
    DEF_NAME_TYPE_PAIR(distance_weighted, YAC_INTERP_SPMAP_DIST),
    DEF_NAME_TYPE_PAIR(arithmetic_average, YAC_INTERP_SPMAP_AVG))

  *weighted_param =
    yac_param_enum_new(
      "weighted",
      (int *)weight_type,
      YAC_INTERP_SPMAP_WEIGHTED_DEFAULT,
      weighted_enum_table, weighted_enum_table_size,
      WEIGHTED_HAS_DEFAULT, WEIGHTED_IS_DEFINED);
}

/**
 * @brief Generates the configuration parameter for accessing the spmap
 *        overwrite configuration.
 *
 *
 * @param[in]  element Pointer to a overwrite configuration element.
 * @param[out] param_ptr Pointer to a parameter handle.
 * @return int Returns 0 on success, or a negative value on failure.
 */
static int spmap_overwrite_config_get_param(
  void * element,
  struct yac_param ** param_ptr) {

  struct yac_spmap_overwrite_config * overwrite_config =
    (struct yac_spmap_overwrite_config *)element;

  // Generate parameter for the point selection of the overwrite config
  struct yac_param * condition_param =
    yac_point_selection_get_param(
      "condition", &overwrite_config->src_point_selection);

  // Generate parameters for the basic SPMAP config parameters of the
  // overwrite config
  struct yac_interp_spmap_basic_config * oc = &overwrite_config->config;
  struct yac_param * spread_distance_param;
  struct yac_param * max_search_distance_param;
  struct yac_param * weighted_param;
  spmap_create_basic_params(
    &oc->spread_distance,
    &oc->max_search_distance,
    &oc->weight_type,
    &spread_distance_param, &max_search_distance_param, &weighted_param);

  // Combine the parameters into a struct parameter for the overwrite config
  struct yac_param * overwrite_sub_params[] = {
    condition_param,
    spread_distance_param,
    max_search_distance_param,
    weighted_param,
  };
  *param_ptr =
    yac_param_struct_new(
      "overwrite", overwrite_sub_params,
      sizeof(overwrite_sub_params) / sizeof(overwrite_sub_params[0]));

  return 0;
}

/**
 * @brief Creates a overwrite configuration, initialises it to the default
 *        values, and generate a parameter object to access it.
 *
 * @param[out] element_ptr Pointer to a overwrite configuration handle.
 * @param[out]  param_ptr   Pointer to a parameter handle.
 *
 * @return 0 on success, non-zero error code on failure.
 */
static int create_spmap_overwrite_entry(
  void ** element_ptr,
  struct yac_param ** param_ptr) {

  // create default config for the new entry
  struct yac_spmap_overwrite_config * overwrite_config =
    xmalloc(1 * sizeof(*overwrite_config));
  overwrite_config->src_point_selection = NULL;
  overwrite_config->config.spread_distance =
    YAC_INTERP_SPMAP_SPREAD_DISTANCE_DEFAULT;
  overwrite_config->config.max_search_distance =
    YAC_INTERP_SPMAP_MAX_SEARCH_DISTANCE_DEFAULT;
  overwrite_config->config.weight_type = YAC_INTERP_SPMAP_WEIGHTED_DEFAULT;

  // set newly create config
  *element_ptr = overwrite_config;

  // generate interpolation method configuration parameter for
  // the new config
  int ret =
    spmap_overwrite_config_get_param(overwrite_config, param_ptr);

  // return status of the parameter creation
  return ret;
}

/**
 * @brief Generates the parameter object for accessing the provided spmap
 *        configuration object.
 *
 * @param[in] config Pointer the a spmap configuration structure.
 * @return Pointer to the parameter object.
 */
static struct yac_param *config_spmap_get_param(
  struct yac_interp_method_config const *config) {

  struct yac_interp_method_config_spmap *config_spmap =
    (struct yac_interp_method_config_spmap *)config;

  enum {
    SCALE_HAS_DEFAULT = 1,
    SCALE_IS_DEFINED = 1,
  };

  // Generate parameters for the basic SPMAP config parameters
  struct yac_param *spread_distance_param;
  struct yac_param *max_search_distance_param;
  struct yac_param *weighted_param;
  spmap_create_basic_params(
    &config_spmap->config_spmap.default_config.basic.spread_distance,
    &config_spmap->config_spmap.default_config.basic.max_search_distance,
    &config_spmap->config_spmap.default_config.basic.weight_type,
    &spread_distance_param, &max_search_distance_param, &weighted_param);

  DEF_NAME_TYPE_PAIRS(
    scale_enum_table,
    DEF_NAME_TYPE_PAIR(none, YAC_INTERP_SPMAP_NONE),
    DEF_NAME_TYPE_PAIR(srcarea, YAC_INTERP_SPMAP_SRCAREA),
    DEF_NAME_TYPE_PAIR(invtgtarea, YAC_INTERP_SPMAP_INVTGTAREA),
    DEF_NAME_TYPE_PAIR(fracarea, YAC_INTERP_SPMAP_FRACAREA))
  struct yac_param *scale_param =
    yac_param_enum_new(
      "scale",
      (int *)&config_spmap->config_spmap.default_config.scale_config.type,
      YAC_INTERP_SPMAP_SCALE_TYPE_DEFAULT,
      scale_enum_table, scale_enum_table_size,
      SCALE_HAS_DEFAULT, SCALE_IS_DEFINED);

  struct yac_param *src_cell_area_subparam =
    spmap_cell_area_config_build_subparam(
      config_spmap->config_spmap.default_config.scale_config.src);

  // Generate parameter for the source cell area config.
  struct yac_param * src_cell_area_param =
    yac_param_oneof_new(
      "src_cell_area", spmap_cell_area_config_factory,
      (void**)&config_spmap->config_spmap.default_config.scale_config.src,
      src_cell_area_subparam,
      (config_spmap->config_spmap.default_config.scale_config.src == NULL) ||
      (config_spmap->config_spmap.default_config.scale_config.src->type ==
        YAC_INTERP_SPMAP_CELL_AREA_YAC));

  struct yac_param *tgt_cell_area_subparam =
    spmap_cell_area_config_build_subparam(
      config_spmap->config_spmap.default_config.scale_config.tgt);

  // Generate parameter for the target cell area config.
  struct yac_param * tgt_cell_area_param =
    yac_param_oneof_new(
      "tgt_cell_area", spmap_cell_area_config_factory,
      (void**)&config_spmap->config_spmap.default_config.scale_config.tgt,
      tgt_cell_area_subparam,
      (config_spmap->config_spmap.default_config.scale_config.tgt == NULL) ||
      (config_spmap->config_spmap.default_config.scale_config.tgt->type ==
        YAC_INTERP_SPMAP_CELL_AREA_YAC));

  // Generate parameter for the overwrite configuration.
  struct yac_param *overwrite_param =
    yac_param_list_new(
      "overwrite",
      (void ***)&config_spmap->config_spmap.overwrite_configs,
      create_spmap_overwrite_entry,
      spmap_overwrite_config_get_param);

  struct yac_param *root_param_array[] = {
    spread_distance_param,
    max_search_distance_param,
    weighted_param,
    scale_param,
    src_cell_area_param,
    tgt_cell_area_param,
    overwrite_param,
  };

  // Combine all parameters into a struct parameter for the whole SPMAP config.
  return yac_param_struct_new(
    "source_to_target_map",
    root_param_array,
    sizeof(root_param_array) / sizeof(root_param_array[0]));
}

static struct yac_interp_method_config_vtable yac_interp_method_config_vtable_spmap = {
  .delete = config_spmap_delete,
  .copy = config_spmap_copy,
  .compare = config_spmap_compare,
  .get_pack_size = config_spmap_get_pack_size,
  .pack = config_spmap_pack,
  .get_type = config_spmap_get_type,
  .generate = config_spmap_generate,
  .get_param = config_spmap_get_param,
};

static struct yac_interp_method_config_spmap *
  yac_interp_method_config_spmap_new_(void) {
  struct yac_interp_method_config_spmap *config_spmap =
    xmalloc(sizeof(*config_spmap));
  config_spmap->vtable = &yac_interp_method_config_vtable_spmap;
  config_spmap->config_spmap.default_config.basic.spread_distance =
    YAC_INTERP_SPMAP_SPREAD_DISTANCE_DEFAULT;
  config_spmap->config_spmap.default_config.basic.max_search_distance =
    YAC_INTERP_SPMAP_MAX_SEARCH_DISTANCE_DEFAULT;
  config_spmap->config_spmap.default_config.basic.weight_type =
    YAC_INTERP_SPMAP_WEIGHTED_DEFAULT;
  config_spmap->config_spmap.default_config.scale_config.type =
    YAC_INTERP_SPMAP_SCALE_TYPE_DEFAULT;
  config_spmap->config_spmap.default_config.scale_config.src = NULL;
  config_spmap->config_spmap.default_config.scale_config.tgt = NULL;
  config_spmap->config_spmap.overwrite_configs = NULL;
  return config_spmap;
}

struct yac_interp_method_config *
  yac_interp_method_config_default_spmap_new(void) {
  struct yac_interp_method_config_spmap *config_spmap =
    yac_interp_method_config_spmap_new_();
  yac_interp_method_config_spmap_init_from(&config_spmap->config_spmap, NULL);
  return (struct yac_interp_method_config *)config_spmap;
}

struct yac_interp_method_config *yac_interp_method_config_spmap_unpack(
  void *buffer, int buffer_size, int *position, MPI_Comm comm) {
  struct yac_interp_method_config_spmap *config_spmap =
    yac_interp_method_config_spmap_new_();

  // Unpack into a temporary heap config, then copy inline and free.
  struct yac_interp_spmap_config *tmp = NULL;
  yac_interp_spmap_config_unpack(buffer, buffer_size, position, &tmp, comm);
  yac_interp_method_config_spmap_init_from(&config_spmap->config_spmap, tmp);
  yac_interp_spmap_config_delete(tmp);

  yac_spmap_overwrite_configs_unpack(
    buffer, buffer_size, position,
    (struct yac_spmap_overwrite_config ***)
      &config_spmap->config_spmap.overwrite_configs, comm);
  return (struct yac_interp_method_config *)config_spmap;
}
