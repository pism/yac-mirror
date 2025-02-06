// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <mpi.h>

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "tests.h"
#include "test_common.h"
#include "yac.h"

#define RAD (0.01745329251994329576923690768489) // M_PI / 180
#define FRAC_MASK_TOL (1e-12)

struct interp_weights_data {
  double frac_mask_fallback_value;
  double scaling_factor;
  double scaling_summand;
  size_t num_fixed_values;
  double * fixed_values;
  size_t * num_tgt_per_fixed_value;
  size_t * tgt_idx_fixed;
  size_t num_wgt_tgt;
  size_t * wgt_tgt_idx;
  size_t * num_src_per_tgt;
  double * weights;
  size_t * src_field_idx;
  size_t * src_idx;
  size_t num_src_fields;
  size_t * src_field_buffer_sizes;
};

static void compute_tgt_field(
  double *** src_field_buffer, double *** src_frac_mask_buffer,
  double ** tgt_field, size_t collection_size,
  struct interp_weights_data interp_weights_data);

static void interp_weights_data_free(
  struct interp_weights_data * interp_weights_data);

static void multi_compute_weights(
  double const tgt_coords[3], int src_cell_id, size_t src_cell_idx,
  int const ** global_results_points, double ** result_weights,
  size_t * result_count, void * user_data);

static struct interp_weights_data get_interp_weights_data(int field_id);

/**
 * This test checks the user interface of the raw data exchange. Various
 * configurations are checked:
 * - with/without fractional masking (two different fractional masks)
 * - with/without asynchronous get
 * - process roles (only source, only target, both source and target, neither)
 * - single source field
 * - multiple source fields
 */

int main(void) {

  // initialise YAC
  yac_cinit();
  yac_cdef_calendar(YAC_PROLEPTIC_GREGORIAN);
  yac_cdef_datetime("2000-01-01T00:00:00", "2000-01-02T00:00:00");

  int size, rank;
  MPI_Comm_rank ( MPI_COMM_WORLD, &rank );
  MPI_Comm_size ( MPI_COMM_WORLD, &size );

  if (size != 4) {
    PUT_ERR("ERROR: wrong number of processes");
    yac_cfinalize();
    return TEST_EXIT_CODE;
  }

  int is_src = rank <= 1;
  int is_tgt = (rank >= 1) && (rank < 3);
  int src_rank = rank;
  int tgt_rank = rank - 1;

  // define local components
  int comp_ids[2], src_comp_id, tgt_comp_id;
  int num_comps = 0;
  char const * src_comp_name = "source_component";
  char const * tgt_comp_name = "target_component";
  char const * comp_names[2];
  if (is_src) comp_names[num_comps++] = src_comp_name;
  if (is_tgt) comp_names[num_comps++] = tgt_comp_name;
  yac_cdef_comps(comp_names, num_comps, comp_ids);
  tgt_comp_id = is_tgt?comp_ids[--num_comps]:-1;
  src_comp_id = is_src?comp_ids[--num_comps]:-1;

  // define local grids
  int src_grid_id, tgt_grid_id;
  // quarter of the source grid is masked out
  int src_cell_mask_id_quarter;
  // half of the source grid is masked out (one complete process)
  int src_cell_mask_id_half;
  // half of the source grid is masked out (one complete process)
  int tgt_cell_mask_id_half;
  // of of the target grid is masked out (one complete process)
  char const * src_grid_name = "source_grid";
  char const * tgt_grid_name = "target_grid";
  if (is_src) {
    int nbr_vertices[2] = {2,3};
    int cyclic[2] = {0, 0};
    double x_vertices[2][2] = {{-1.0,0.0}, {0.0,1.0}};
    double y_vertices[3] = {-1.0,0.0,1.0};
    int src_cell_is_valid[2][2][2] = {{{0,1},{1,1}},{{1,1},{0,0}}};
    int global_cell_ids[2][2] = {{0,2}, {1,3}};
    for (int i = 0; i < nbr_vertices[0]; ++i) x_vertices[src_rank][i] *= RAD;
    for (int i = 0; i < nbr_vertices[1]; ++i) y_vertices[i] *= RAD;
    yac_cdef_grid_reg2d(
      src_grid_name, nbr_vertices, cyclic,
      x_vertices[src_rank], y_vertices, &src_grid_id);
    yac_cset_global_index(
      global_cell_ids[src_rank], YAC_LOCATION_CELL, src_grid_id);
    yac_cdef_mask(
      src_grid_id, (nbr_vertices[0] - 1) * (nbr_vertices[1] - 1),
      YAC_LOCATION_CELL, src_cell_is_valid[0][src_rank],
      &src_cell_mask_id_quarter);
    yac_cdef_mask(
      src_grid_id, (nbr_vertices[0] - 1) * (nbr_vertices[1] - 1),
      YAC_LOCATION_CELL, src_cell_is_valid[1][src_rank],
      &src_cell_mask_id_half);
  } else {
    src_grid_id = -1;
    src_cell_mask_id_quarter = -1;
    src_cell_mask_id_half = -1;
  }
  if (is_tgt) {
    int nbr_vertices[2] = {4,3};
    int cyclic[2] = {0, 0};
    double x_vertices[4] = {-1.5,-0.5,0.5,1.5};
    double y_vertices[2][3] = {{-1.5,-0.5,0.5}, {-0.5,0.5,1.5}};
    int tgt_cell_is_valid[2][6] = {{0,0,0, 0,0,0},{0,0,0, 1,1,1}};
    for (int i = 0; i < nbr_vertices[0]; ++i) x_vertices[i] *= RAD;
    for (int i = 0; i < nbr_vertices[1]; ++i) y_vertices[tgt_rank][i] *= RAD;
    yac_cdef_grid_reg2d(
      tgt_grid_name, nbr_vertices, cyclic,
      x_vertices, y_vertices[tgt_rank], &tgt_grid_id);
    yac_cdef_mask(
      tgt_grid_id, (nbr_vertices[0] - 1) * (nbr_vertices[1] - 1),
      YAC_LOCATION_CELL, tgt_cell_is_valid[tgt_rank],
      &tgt_cell_mask_id_half);
  } else {
    tgt_grid_id = -1;
    tgt_cell_mask_id_half = -1;
  }

  // define cell points
  int src_cell_point_id, tgt_cell_point_id, tgt_vertex_point_id;
  if (is_src) {
    int num_cells[2] = {1,2};
    double x_cells[2][2] = {{-0.5}, {0.5}};
    double y_cells[2] = {-0.5,0.5};
    for (int i = 0; i < num_cells[0]; ++i) x_cells[src_rank][i] *= RAD;
    for (int i = 0; i < num_cells[1]; ++i) y_cells[i] *= RAD;
    yac_cdef_points_reg2d(
      src_grid_id, num_cells, YAC_LOCATION_CELL,
      x_cells[src_rank], y_cells, &src_cell_point_id);
  } else {
    src_cell_point_id = -1;
  }
  if (is_tgt) {
    int num_cells[2] = {3,2};
    int num_vertices[2] = {4,3};
    double x_cells[3] = {-1.0,0.0,1.0};
    double y_cells[2][2] = {{-1.0,0.0}, {0.0,1.0}};
    double x_vertices[4] = {-1.5,-0.5,0.5,1.5};
    double y_vertices[2][3] = {{-1.5,-0.5,0.5}, {-0.5,0.5,1.5}};
    for (int i = 0; i < num_cells[0]; ++i) x_cells[i] *= RAD;
    for (int i = 0; i < num_cells[1]; ++i) y_cells[tgt_rank][i] *= RAD;
    for (int i = 0; i < num_vertices[0]; ++i) x_vertices[i] *= RAD;
    for (int i = 0; i < num_vertices[1]; ++i) y_vertices[tgt_rank][i] *= RAD;
    yac_cdef_points_reg2d(
      tgt_grid_id, num_cells, YAC_LOCATION_CELL,
      x_cells, y_cells[tgt_rank], &tgt_cell_point_id);
    yac_cdef_points_reg2d(
      tgt_grid_id, num_vertices, YAC_LOCATION_CORNER,
      x_vertices, y_vertices[tgt_rank], &tgt_vertex_point_id);
  } else {
    tgt_cell_point_id = -1;
    tgt_vertex_point_id = -1;
  }

  // define fields
  int src_field_id, tgt_field_id;
  int src_field_frac_id, tgt_field_frac_id;
  int src_field_multi_id, tgt_field_multi_id;
  int src_field_half_id, tgt_field_half_id;
  int src_field_full_id, tgt_field_full_id;
  int src_field_half_frac_id, tgt_field_half_frac_id;
  int src_field_full_frac_id, tgt_field_full_frac_id;
  char const * src_field_name = "source_field";
  char const * tgt_field_name = "target_field";
  char const * src_field_frac_name = "source_field_frac";
  char const * tgt_field_frac_name = "target_field_frac";
  char const * src_field_multi_name = "source_field_multi";
  char const * tgt_field_multi_name = "target_field_multi";
  char const * src_field_full_name = "source_field_full";
  char const * tgt_field_full_name = "target_field_full";
  char const * src_field_half_name = "source_field_half";
  char const * tgt_field_half_name = "target_field_half";
  char const * src_field_full_frac_name = "source_field_full_frac";
  char const * tgt_field_full_frac_name = "target_field_full_frac";
  char const * src_field_half_frac_name = "source_field_half_frac";
  char const * tgt_field_half_frac_name = "target_field_half_frac";
  if (is_src) {
    yac_cdef_field_mask(
      src_field_name, src_comp_id, &src_cell_point_id,
      &src_cell_mask_id_quarter, 1, 1, "1", YAC_TIME_UNIT_SECOND,
      &src_field_id);
    yac_cdef_field_mask(
      src_field_frac_name, src_comp_id, &src_cell_point_id,
      &src_cell_mask_id_quarter, 1, 1, "1", YAC_TIME_UNIT_SECOND,
      &src_field_frac_id);
    yac_cdef_field(
      src_field_full_name, src_comp_id, &src_cell_point_id, 1, 1,
      "1", YAC_TIME_UNIT_SECOND, &src_field_full_id);
    yac_cdef_field_mask(
      src_field_half_name, src_comp_id, &src_cell_point_id,
      &src_cell_mask_id_half, 1, 1, "1", YAC_TIME_UNIT_SECOND,
      &src_field_half_id);
    yac_cdef_field(
      src_field_full_frac_name, src_comp_id, &src_cell_point_id, 1, 1,
      "1", YAC_TIME_UNIT_SECOND, &src_field_full_frac_id);
    yac_cdef_field_mask(
      src_field_half_frac_name, src_comp_id, &src_cell_point_id,
      &src_cell_mask_id_half, 1, 1, "1", YAC_TIME_UNIT_SECOND,
      &src_field_half_frac_id);
    int multi_cell_point_id[2] = {src_cell_point_id, src_cell_point_id};
    yac_cdef_field(
      src_field_multi_name, src_comp_id, multi_cell_point_id,
      2, 1, "1", YAC_TIME_UNIT_SECOND, &src_field_multi_id);
  } else {
    src_field_id = -1;
    src_field_frac_id = -1;
    src_field_full_id = -1;
    src_field_half_id = -1;
    src_field_full_frac_id = -1;
    src_field_half_frac_id = -1;
    src_field_multi_id = -1;
  }
  if (is_tgt) {
    yac_cdef_field(
      tgt_field_name, tgt_comp_id, &tgt_cell_point_id, 1, 1,
      "1", YAC_TIME_UNIT_SECOND, &tgt_field_id);
    yac_cdef_field(
      tgt_field_frac_name, tgt_comp_id, &tgt_cell_point_id, 1, 1,
      "1", YAC_TIME_UNIT_SECOND, &tgt_field_frac_id);
    yac_cdef_field(
      tgt_field_full_name, tgt_comp_id, &tgt_cell_point_id, 1, 1,
      "1", YAC_TIME_UNIT_SECOND, &tgt_field_full_id);
    yac_cdef_field_mask(
      tgt_field_half_name, tgt_comp_id, &tgt_cell_point_id,
      &tgt_cell_mask_id_half, 1, 1, "1", YAC_TIME_UNIT_SECOND,
      &tgt_field_half_id);
    yac_cdef_field(
      tgt_field_full_frac_name, tgt_comp_id, &tgt_cell_point_id, 1, 1,
      "1", YAC_TIME_UNIT_SECOND, &tgt_field_full_frac_id);
    yac_cdef_field_mask(
      tgt_field_half_frac_name, tgt_comp_id, &tgt_cell_point_id,
      &tgt_cell_mask_id_half, 1, 1, "1", YAC_TIME_UNIT_SECOND,
      &tgt_field_half_frac_id);
    yac_cdef_field(
      tgt_field_multi_name, tgt_comp_id, &tgt_vertex_point_id, 1, 1,
      "1", YAC_TIME_UNIT_SECOND, &tgt_field_multi_id);
  } else {
    tgt_field_id = -1;
    tgt_field_frac_id = -1;
    tgt_field_full_id = -1;
    tgt_field_half_id = -1;
    tgt_field_full_frac_id = -1;
    tgt_field_half_frac_id = -1;
    tgt_field_multi_id = -1;
  }

  if (is_src)
    yac_cadd_compute_weights_callback(
      multi_compute_weights, NULL, "multi_compute_weights");

  // define couples
  double fixed_value = -2.0;
  int interp_stack_config;
  yac_cget_interp_stack_config(&interp_stack_config);
  yac_cadd_interp_stack_config_conservative(
    interp_stack_config, 1, 0, 1, YAC_CONSERV_DESTAREA);
  yac_cadd_interp_stack_config_fixed(interp_stack_config, fixed_value);
  int ext_couple_config;
  yac_cget_ext_couple_config(&ext_couple_config);
  yac_cset_ext_couple_config_use_raw_exchange(
    ext_couple_config, 1);
  yac_cdef_couple_custom(
    src_comp_name, src_grid_name, src_field_name,
    tgt_comp_name, tgt_grid_name, tgt_field_name,
    "1", YAC_TIME_UNIT_SECOND, YAC_REDUCTION_TIME_NONE,
    interp_stack_config, 0, 0, ext_couple_config);
  yac_cdef_couple_custom(
    src_comp_name, src_grid_name, src_field_frac_name,
    tgt_comp_name, tgt_grid_name, tgt_field_frac_name,
    "1", YAC_TIME_UNIT_SECOND, YAC_REDUCTION_TIME_NONE,
    interp_stack_config, 0, 0, ext_couple_config);
  yac_cdef_couple_custom(
    src_comp_name, src_grid_name, src_field_full_name,
    tgt_comp_name, tgt_grid_name, tgt_field_half_name,
    "2", YAC_TIME_UNIT_SECOND, YAC_REDUCTION_TIME_AVERAGE,
    interp_stack_config, 0, 0, ext_couple_config);
  yac_cdef_couple_custom(
    src_comp_name, src_grid_name, src_field_half_name,
    tgt_comp_name, tgt_grid_name, tgt_field_full_name,
    "2", YAC_TIME_UNIT_SECOND, YAC_REDUCTION_TIME_AVERAGE,
    interp_stack_config, 0, 0, ext_couple_config);
  yac_cdef_couple_custom(
    src_comp_name, src_grid_name, src_field_full_frac_name,
    tgt_comp_name, tgt_grid_name, tgt_field_half_frac_name,
    "2", YAC_TIME_UNIT_SECOND, YAC_REDUCTION_TIME_AVERAGE,
    interp_stack_config, 0, 0, ext_couple_config);
  yac_cdef_couple_custom(
    src_comp_name, src_grid_name, src_field_half_frac_name,
    tgt_comp_name, tgt_grid_name, tgt_field_full_frac_name,
    "2", YAC_TIME_UNIT_SECOND, YAC_REDUCTION_TIME_AVERAGE,
    interp_stack_config, 0, 0, ext_couple_config);
  yac_cfree_interp_stack_config(interp_stack_config);
  yac_cget_interp_stack_config(&interp_stack_config);
  yac_cadd_interp_stack_config_user_callback(
    interp_stack_config, "multi_compute_weights");
  yac_cadd_interp_stack_config_fixed(interp_stack_config, fixed_value);
  yac_cdef_couple_custom(
    src_comp_name, src_grid_name, src_field_multi_name,
    tgt_comp_name, tgt_grid_name, tgt_field_multi_name,
    "1", YAC_TIME_UNIT_SECOND, YAC_REDUCTION_TIME_NONE,
    interp_stack_config, 0, 0, ext_couple_config);
  yac_cfree_ext_couple_config(ext_couple_config);
  yac_cfree_interp_stack_config(interp_stack_config);

  // enable fractional masking
  double frac_mask_fallback_value = 3.0;
  yac_cenable_field_frac_mask(
    src_comp_name, src_grid_name, src_field_frac_name,
    frac_mask_fallback_value);
  yac_cenable_field_frac_mask(
    src_comp_name, src_grid_name, src_field_full_frac_name,
    frac_mask_fallback_value);
  yac_cenable_field_frac_mask(
    src_comp_name, src_grid_name, src_field_half_frac_name,
    frac_mask_fallback_value);

  // end definition phase
  yac_cenddef();

  // extract interpolation weight data
  struct interp_weights_data interp_weights_data =
    get_interp_weights_data(tgt_field_id);
  struct interp_weights_data interp_weights_data_frac =
    get_interp_weights_data(tgt_field_frac_id);
  struct interp_weights_data interp_weights_data_full2half =
    get_interp_weights_data(tgt_field_half_id);
  struct interp_weights_data interp_weights_data_half2full =
    get_interp_weights_data(tgt_field_full_id);
  struct interp_weights_data interp_weights_data_full2half_frac =
    get_interp_weights_data(tgt_field_half_frac_id);
  struct interp_weights_data interp_weights_data_half2full_frac =
    get_interp_weights_data(tgt_field_full_frac_id);
  struct interp_weights_data interp_weights_data_multi =
    get_interp_weights_data(tgt_field_multi_id);

  size_t collection_size = 1;
  enum {
    NUM_SRC_FIELDS = 1, NUM_SRC_FIELDS_MULTI = 2,
    MAX_COLLECTION_SIZE = 1, NUM_TGT_CELLS = 6, NUM_TGT_VERTICES = 12};
  double const tol = 1e-2;

  // allocate source field buffer
  size_t sum_src_field_buffer_sizes = 0;
  for (size_t i = 0; i < interp_weights_data.num_src_fields; ++i)
    sum_src_field_buffer_sizes +=
      interp_weights_data.src_field_buffer_sizes[i];
  double * src_field_buffer_1d =
    malloc(
      collection_size * sum_src_field_buffer_sizes *
      sizeof(*src_field_buffer_1d));
  double *** src_field_buffer =
    malloc(collection_size * sizeof(*src_field_buffer));
  for (size_t i = 0, offset = 0; i < collection_size; ++i) {
    src_field_buffer[i] =
      malloc(interp_weights_data.num_src_fields * sizeof(**src_field_buffer));
    for (size_t j = 0; j < interp_weights_data.num_src_fields; ++j) {
      src_field_buffer[i][j] = src_field_buffer_1d + offset;
        offset += interp_weights_data.src_field_buffer_sizes[j];
    }
  }
  size_t sum_frac_src_field_buffer_sizes = 0;
  for (size_t i = 0; i < interp_weights_data_frac.num_src_fields; ++i)
    sum_frac_src_field_buffer_sizes +=
      interp_weights_data_frac.src_field_buffer_sizes[i];
  double * src_field_frac_buffer_1d =
    malloc(
      collection_size * sum_frac_src_field_buffer_sizes *
      sizeof(*src_field_frac_buffer_1d));
  double *** src_field_frac_buffer =
    malloc(collection_size * sizeof(*src_field_frac_buffer));
  for (size_t i = 0, offset = 0; i < collection_size; ++i) {
    src_field_frac_buffer[i] =
      malloc(
        interp_weights_data_frac.num_src_fields *
        sizeof(**src_field_frac_buffer));
    for (size_t j = 0; j < interp_weights_data_frac.num_src_fields; ++j) {
      src_field_frac_buffer[i][j] = src_field_frac_buffer_1d + offset;
      offset += interp_weights_data_frac.src_field_buffer_sizes[j];
    }
  }
  double * src_frac_mask_buffer_1d =
    malloc(
      collection_size * sum_frac_src_field_buffer_sizes *
      sizeof(*src_frac_mask_buffer_1d));
  double *** src_frac_mask_buffer =
    malloc(collection_size * sizeof(*src_frac_mask_buffer));
  for (size_t i = 0, offset = 0; i < collection_size; ++i) {
    src_frac_mask_buffer[i] =
      malloc(
        interp_weights_data_frac.num_src_fields *
        sizeof(**src_frac_mask_buffer));
    for (size_t j = 0; j < interp_weights_data_frac.num_src_fields; ++j) {
      src_frac_mask_buffer[i][j] = src_frac_mask_buffer_1d + offset;
      offset += interp_weights_data_frac.src_field_buffer_sizes[j];
    }
  }
  size_t sum_full2half_src_field_buffer_sizes = 0;
  for (size_t i = 0; i < interp_weights_data_full2half.num_src_fields; ++i)
    sum_full2half_src_field_buffer_sizes +=
      interp_weights_data_full2half.src_field_buffer_sizes[i];
  double * src_full2half_field_buffer_1d =
    malloc(
      collection_size * sum_full2half_src_field_buffer_sizes *
      sizeof(*src_full2half_field_buffer_1d));
  double *** src_full2half_field_buffer =
    malloc(collection_size * sizeof(*src_full2half_field_buffer));
  for (size_t i = 0, offset = 0; i < collection_size; ++i) {
    src_full2half_field_buffer[i] =
      malloc(
        interp_weights_data_full2half.num_src_fields *
        sizeof(**src_full2half_field_buffer));
    for (size_t j = 0; j < interp_weights_data_full2half.num_src_fields; ++j) {
      src_full2half_field_buffer[i][j] =
        src_full2half_field_buffer_1d + offset;
      offset +=
        interp_weights_data_full2half.src_field_buffer_sizes[j];
    }
  }
  double * src_full2half_frac_mask_buffer_1d =
    malloc(
      collection_size * sum_full2half_src_field_buffer_sizes *
      sizeof(*src_full2half_frac_mask_buffer_1d));
  double *** src_full2half_frac_mask_buffer =
    malloc(collection_size * sizeof(*src_full2half_frac_mask_buffer));
  for (size_t i = 0, offset = 0; i < collection_size; ++i) {
    src_full2half_frac_mask_buffer[i] =
      malloc(
        interp_weights_data_full2half_frac.num_src_fields *
        sizeof(**src_full2half_frac_mask_buffer));
    for (size_t j = 0; j < interp_weights_data_full2half_frac.num_src_fields;
         ++j) {
      src_full2half_frac_mask_buffer[i][j] =
        src_full2half_frac_mask_buffer_1d + offset;
      offset +=
        interp_weights_data_full2half_frac.src_field_buffer_sizes[j];
    }
  }
  size_t sum_half2full_src_field_buffer_sizes = 0;
  for (size_t i = 0; i < interp_weights_data_half2full.num_src_fields; ++i)
    sum_half2full_src_field_buffer_sizes +=
      interp_weights_data_half2full.src_field_buffer_sizes[i];
  double * src_half2full_field_buffer_1d =
    malloc(
      collection_size * sum_half2full_src_field_buffer_sizes *
      sizeof(*src_half2full_field_buffer_1d));
  double *** src_half2full_field_buffer =
    malloc(collection_size * sizeof(*src_half2full_field_buffer));
  for (size_t i = 0, offset = 0; i < collection_size; ++i) {
    src_half2full_field_buffer[i] =
      malloc(
        interp_weights_data_half2full.num_src_fields *
        sizeof(**src_half2full_field_buffer));
    for (size_t j = 0; j < interp_weights_data_half2full.num_src_fields; ++j) {
      src_half2full_field_buffer[i][j] =
        src_half2full_field_buffer_1d + offset;
      offset +=
        interp_weights_data_half2full.src_field_buffer_sizes[j];
    }
  }
  double * src_half2full_frac_mask_buffer_1d =
    malloc(
      collection_size * sum_half2full_src_field_buffer_sizes *
      sizeof(*src_half2full_frac_mask_buffer_1d));
  double *** src_half2full_frac_mask_buffer =
    malloc(collection_size * sizeof(*src_half2full_frac_mask_buffer));
  for (size_t i = 0, offset = 0; i < collection_size; ++i) {
    src_half2full_frac_mask_buffer[i] =
      malloc(
        interp_weights_data_half2full_frac.num_src_fields *
        sizeof(**src_half2full_frac_mask_buffer));
    for (size_t j = 0; j < interp_weights_data_half2full_frac.num_src_fields;
         ++j) {
      src_half2full_frac_mask_buffer[i][j] =
        src_half2full_frac_mask_buffer_1d + offset;
      offset +=
        interp_weights_data_half2full_frac.src_field_buffer_sizes[j];
    }
  }
  double *** src_field_multi_buffer =
    malloc(collection_size * sizeof(*src_field_multi_buffer));
  for (size_t i = 0; i < collection_size; ++i) {
    src_field_multi_buffer[i] =
      malloc(
        interp_weights_data_multi.num_src_fields *
        sizeof(**src_field_multi_buffer));
    for (size_t j = 0; j < interp_weights_data_multi.num_src_fields; ++j) {
      src_field_multi_buffer[i][j] =
        malloc(
          interp_weights_data_multi.src_field_buffer_sizes[j] *
          sizeof(***src_field_multi_buffer));
    }
  }

  int info, send_info, recv_info, ierror;
  enum {NUM_TESTS_BASIC = 3, NUM_TESTS_FRAC = 4, NUM_TIMESTEPS = 6};

  switch (1 * is_src + 2 * is_tgt) {
    case (0): { // neither source nor target
      break;
    }
    case (1): { // only source

      // send source data
      double src_field_data[MAX_COLLECTION_SIZE][NUM_SRC_FIELDS][2] =
        {{{0+1,2+1}}};
      double * src_field_[MAX_COLLECTION_SIZE][NUM_SRC_FIELDS];
      double ** src_field[MAX_COLLECTION_SIZE];
      for (size_t i = 0; i < collection_size; ++i) {
        for (size_t j = 0; j < NUM_SRC_FIELDS; ++j) {
          src_field_[i][j] = src_field_data[i][j];
        }
        src_field[i] = src_field_[i];
      }

      double src_frac_mask_data
        [2][MAX_COLLECTION_SIZE][NUM_SRC_FIELDS][2] =
          {{{{1,1}}},{{{0.5,0.5}}}};
      double * src_frac_mask_
        [2][MAX_COLLECTION_SIZE][NUM_SRC_FIELDS];
      double ** src_frac_mask[2][MAX_COLLECTION_SIZE];
      for (size_t t = 0; t < 2; ++t) {
        for (size_t i = 0; i < collection_size; ++i) {
          for (size_t j = 0; j < NUM_SRC_FIELDS; ++j) {
            src_frac_mask_[t][i][j] = src_frac_mask_data[t][i][j];
          }
          src_frac_mask[t][i] = src_frac_mask_[t][i];
        }
      }
      for (size_t t = 0; t < NUM_TESTS_BASIC; ++t) {
        yac_cput(
          src_field_id, (int)collection_size, src_field, &info, &ierror);
        yac_cwait(src_field_id);
      }

      for (size_t t = 0; t < NUM_TESTS_FRAC; ++t) {

        // send source data and fractional mask
        yac_cput_frac(
          src_field_frac_id, (int)collection_size,
          src_field, src_frac_mask[t&1], &info, &ierror);
      }

      for (size_t step = 0; step < NUM_TIMESTEPS; ++step) {
        // send full source data
        yac_cput(
          src_field_full_id, (int)collection_size, src_field, &info, &ierror);

        // send half source data
        yac_cput(
          src_field_half_id, (int)collection_size, src_field, &info, &ierror);

        // send full source data with fractional mask
        yac_cput_frac(
          src_field_full_frac_id, (int)collection_size,
          src_field, src_frac_mask[0], &info, &ierror);

        // send half source data with fractional mask
        yac_cput_frac(
          src_field_half_frac_id, (int)collection_size,
          src_field, src_frac_mask[0], &info, &ierror);
      }

      // send multi source data
      double src_field_multi_data
        [MAX_COLLECTION_SIZE][NUM_SRC_FIELDS_MULTI][2] =
          {{{0+1,2+1},{-0-1,-2-1}}};
      double * src_field_multi_[MAX_COLLECTION_SIZE][NUM_SRC_FIELDS_MULTI];
      double ** src_field_multi[MAX_COLLECTION_SIZE];
      for (size_t i = 0; i < collection_size; ++i) {
        for (size_t j = 0; j < NUM_SRC_FIELDS_MULTI; ++j) {
          src_field_multi_[i][j] = src_field_multi_data[i][j];
        }
        src_field_multi[i] = src_field_multi_[i];
      }
      yac_cput(
        src_field_multi_id, (int)collection_size, src_field_multi,
        &info, &ierror);
      break;
    }
    case (2): { // only target

      for (size_t t = 0; t < NUM_TESTS_BASIC; ++t) {

        // receive source field buffer
        switch (t) {
          default:
          case(0): // blocking get
            yac_cget_raw(
              tgt_field_id, (int)collection_size, src_field_buffer,
              &info, &ierror);
            break;
          case(1): // async get using source field buffer pointers
            yac_cget_raw_async(
              tgt_field_id, (int)collection_size, src_field_buffer,
              &info, &ierror);
            yac_cwait(tgt_field_id);
            break;
          case(2): // async get using 1d source field buffer
            yac_cget_raw_async_(
              tgt_field_id, (int)collection_size, src_field_buffer_1d,
              &info, &ierror);
            yac_cwait(tgt_field_id);
            break;
        }

        // compute target field
        double tgt_field_data[MAX_COLLECTION_SIZE][NUM_TGT_CELLS];
        double * tgt_field[MAX_COLLECTION_SIZE];
        for (size_t i = 0; i < collection_size; ++i) {
          for (size_t j = 0; j < NUM_TGT_CELLS; ++j) {
            tgt_field_data[i][j] = -1.0;
          }
          tgt_field[i] = tgt_field_data[i];
        }
        compute_tgt_field(
          src_field_buffer, NULL, (double**)tgt_field, collection_size,
          interp_weights_data);

        // check results
        double ref_tgt_field_data[NUM_TGT_CELLS] =
          {0.25*(3),0.25*(2+3+4),0.25*(2+4),
          0.25*(3),0.25*(3+4),0.25*(4)};
        for (size_t i = 0; i < collection_size; ++i)
          for (size_t j = 0; j < NUM_TGT_CELLS; ++j)
            if (fabs(tgt_field_data[i][j] - ref_tgt_field_data[j]) > tol)
              PUT_ERR("wrong results");
      }

      for (size_t t = 0; t < NUM_TESTS_FRAC; ++t) {

        // receive source field and source fractional mask
        switch (t) {
          default:
          case(0):
            yac_cget_raw_frac_async(
              tgt_field_frac_id, (int)collection_size,
              src_field_frac_buffer, src_frac_mask_buffer, &info, &ierror);
            yac_cwait(tgt_field_frac_id);
            break;
          case(1):
            yac_cget_raw_frac(
              tgt_field_frac_id, (int)collection_size,
              src_field_frac_buffer, src_frac_mask_buffer, &info, &ierror);
            break;
          case(2):
            yac_cget_raw_frac_async_(
              tgt_field_frac_id, (int)collection_size,
              src_field_frac_buffer_1d, src_frac_mask_buffer_1d,
              &info, &ierror);
            yac_cwait(tgt_field_frac_id);
            break;
          case(3):
            yac_cget_raw_frac_(
              tgt_field_frac_id, (int)collection_size,
              src_field_frac_buffer_1d, src_frac_mask_buffer_1d,
              &info, &ierror);
            break;
        }

        // compute target field
        double tgt_field_frac_data[MAX_COLLECTION_SIZE][NUM_TGT_CELLS];
        double * tgt_field_frac[MAX_COLLECTION_SIZE];
        for (size_t i = 0; i < collection_size; ++i) {
          for (size_t j = 0; j < NUM_TGT_CELLS; ++j) {
            tgt_field_frac_data[i][j] = -1.0;
          }
          tgt_field_frac[i] = tgt_field_frac_data[i];
        }
        compute_tgt_field(
          src_field_frac_buffer, src_frac_mask_buffer,
          (double**)tgt_field_frac, collection_size, interp_weights_data_frac);

        // check results
        double ref_tgt_field_frac_data[NUM_TESTS_FRAC][NUM_TGT_CELLS] =
          {{0.25*(3),0.25*(2+3+4),0.25*(2+4),
            0.25*(3),0.25*(3+4),0.25*(4)},
          {(0.25*(1.0*3))/((0.25*1.0)/(0.25)),
            (0.25*(0.0*2+0.5*3+1.0*4))/((0.25*(0.0+0.5+1.0))/(0.25+0.25+0.25)),
            (0.25*(0.0*2+1.0*4))/((0.25*(0.0+1.0))/(0.25+0.25)),
            (0.25*(0.5*3))/((0.25*0.5)/(0.25)),
            (0.25*(0.5*3+1.0*4))/((0.25*(0.5+1.0))/(0.25+0.25)),
            (0.25*(1.0*4))/((0.25*1.0)/(0.25))}};
        for (size_t i = 0; i < collection_size; ++i)
          for (size_t j = 0; j < NUM_TGT_CELLS; ++j)
            if (fabs(tgt_field_frac_data[i][j] -
                    ref_tgt_field_frac_data[t&1][j]) > tol)
              PUT_ERR("wrong results");
      }

      for (size_t step = 0; step < NUM_TIMESTEPS; ++step) {

        // get data from full source to half target
        yac_cget_raw(
          tgt_field_half_id, (int)collection_size, src_full2half_field_buffer,
          &info, &ierror);

        if ((info == YAC_ACTION_COUPLING) ||
            (info == YAC_ACTION_GET_FOR_RESTART)) {

          // compute target field
          double tgt_field_half_data[MAX_COLLECTION_SIZE][NUM_TGT_CELLS];
          double * tgt_field_half[MAX_COLLECTION_SIZE];
          for (size_t i = 0; i < collection_size; ++i) {
            for (size_t j = 0; j < NUM_TGT_CELLS; ++j) {
              tgt_field_half_data[i][j] = -1.0;
            }
            tgt_field_half[i] = tgt_field_half_data[i];
          }
          compute_tgt_field(
            src_full2half_field_buffer, NULL, (double**)tgt_field_half,
            collection_size, interp_weights_data_full2half);

          // check results
          double ref_tgt_field_half_data[NUM_TGT_CELLS] =
            {-1.0,-1.0,-1.0, 0.25*(3),0.25*(3+4),0.25*(4)};
          for (size_t i = 0; i < collection_size; ++i)
            for (size_t j = 0; j < NUM_TGT_CELLS; ++j)
              if (fabs(
                    tgt_field_half_data[i][j] - ref_tgt_field_half_data[j]) > tol)
                PUT_ERR("wrong results");
        }

        // get data from half source to full target
        yac_cget_raw(
          tgt_field_full_id, (int)collection_size, src_half2full_field_buffer,
          &info, &ierror);

        if ((info == YAC_ACTION_COUPLING) ||
            (info == YAC_ACTION_GET_FOR_RESTART)) {

          // compute target field
          double tgt_field_full_data[MAX_COLLECTION_SIZE][NUM_TGT_CELLS];
          double * tgt_field_full[MAX_COLLECTION_SIZE];
          for (size_t i = 0; i < collection_size; ++i) {
            for (size_t j = 0; j < NUM_TGT_CELLS; ++j) {
              tgt_field_full_data[i][j] = -1.0;
            }
            tgt_field_full[i] = tgt_field_full_data[i];
          }
          compute_tgt_field(
            src_half2full_field_buffer, NULL, (double**)tgt_field_full,
            collection_size, interp_weights_data_half2full);

          // check results
          double ref_tgt_field_full_data[NUM_TGT_CELLS] =
              {0.25*(1+3),0.25*(1+3),fixed_value,
              0.25*(3),0.25*(3),fixed_value};
          for (size_t i = 0; i < collection_size; ++i)
            for (size_t j = 0; j < NUM_TGT_CELLS; ++j)
              if (fabs(
                    tgt_field_full_data[i][j] - ref_tgt_field_full_data[j]) > tol)
                PUT_ERR("wrong results");
        }

        // get data from full source to half target with fractional mask
        yac_cget_raw_frac(
          tgt_field_half_frac_id, (int)collection_size,
          src_full2half_field_buffer, src_full2half_frac_mask_buffer,
          &info, &ierror);

        if ((info == YAC_ACTION_COUPLING) ||
            (info == YAC_ACTION_GET_FOR_RESTART)) {

          // compute target field
          double tgt_field_half_frac_data[MAX_COLLECTION_SIZE][NUM_TGT_CELLS];
          double * tgt_field_half_frac[MAX_COLLECTION_SIZE];
          for (size_t i = 0; i < collection_size; ++i) {
            for (size_t j = 0; j < NUM_TGT_CELLS; ++j) {
              tgt_field_half_frac_data[i][j] = -1.0;
            }
            tgt_field_half_frac[i] = tgt_field_half_frac_data[i];
          }
          compute_tgt_field(
            src_full2half_field_buffer, src_full2half_frac_mask_buffer,
            (double**)tgt_field_half_frac, collection_size,
            interp_weights_data_full2half_frac);

          // check results
          double ref_tgt_field_half_frac_data[NUM_TGT_CELLS] =
            {-1.0,-1.0,-1.0, 0.25*(3),0.25*(3+4),0.25*(4)};
          for (size_t i = 0; i < collection_size; ++i)
            for (size_t j = 0; j < NUM_TGT_CELLS; ++j)
              if (fabs(
                    tgt_field_half_frac_data[i][j] -
                    ref_tgt_field_half_frac_data[j]) > tol)
                PUT_ERR("wrong results");
        }

        // get data from half source to full target with fractional mask
        yac_cget_raw_frac(
          tgt_field_full_frac_id, (int)collection_size,
          src_half2full_field_buffer, src_half2full_frac_mask_buffer,
          &info, &ierror);

        if ((info == YAC_ACTION_COUPLING) ||
            (info == YAC_ACTION_GET_FOR_RESTART)) {

          // compute target field
          double tgt_field_full_frac_data[MAX_COLLECTION_SIZE][NUM_TGT_CELLS];
          double * tgt_field_full_frac[MAX_COLLECTION_SIZE];
          for (size_t i = 0; i < collection_size; ++i) {
            for (size_t j = 0; j < NUM_TGT_CELLS; ++j) {
              tgt_field_full_frac_data[i][j] = -1.0;
            }
            tgt_field_full_frac[i] = tgt_field_full_frac_data[i];
          }
          compute_tgt_field(
            src_half2full_field_buffer, src_half2full_frac_mask_buffer,
            (double**)tgt_field_full_frac, collection_size,
            interp_weights_data_half2full_frac);

          // check results
          double ref_tgt_field_full_frac_data[NUM_TGT_CELLS] =
              {0.25*(1+3),0.25*(1+3),fixed_value,
              0.25*(3),0.25*(3),fixed_value};
          for (size_t i = 0; i < collection_size; ++i)
            for (size_t j = 0; j < NUM_TGT_CELLS; ++j)
              if (fabs(
                    tgt_field_full_frac_data[i][j] -
                    ref_tgt_field_full_frac_data[j]) > tol)
                PUT_ERR("wrong results");
        }
      } // steps

      // receive multi source field buffer
      yac_cget_raw(
        tgt_field_multi_id, (int)collection_size, src_field_multi_buffer,
        &info, &ierror);

      // compute target field
      double tgt_field_multi_data[MAX_COLLECTION_SIZE][NUM_TGT_VERTICES];
      double * tgt_field_multi[MAX_COLLECTION_SIZE];
      for (size_t i = 0; i < collection_size; ++i) {
        for (size_t j = 0; j < NUM_TGT_VERTICES; ++j) {
          tgt_field_multi_data[i][j] = -1.0;
        }
        tgt_field_multi[i] = tgt_field_multi_data[i];
      }
      compute_tgt_field(
        src_field_multi_buffer, NULL, (double**)tgt_field_multi,
        collection_size, interp_weights_data_multi);

      // check results
      double ref_tgt_field_multi_data[NUM_TGT_VERTICES] =
        {fixed_value, 1, 2, fixed_value,
          fixed_value, -3, -4, fixed_value,
          fixed_value, fixed_value, fixed_value, fixed_value};
      for (size_t i = 0; i < collection_size; ++i)
        for (size_t j = 0; j < NUM_TGT_VERTICES; ++j)
          if (fabs(tgt_field_multi_data[i][j] -
                    ref_tgt_field_multi_data[j]) > tol)
            PUT_ERR("wrong results");
      break;
    }
    case (3): { // source and target

      // exchange source field data
      double src_field_data[MAX_COLLECTION_SIZE][NUM_SRC_FIELDS][2] =
        {{{1+1,3+1}}};
      double * src_field_[MAX_COLLECTION_SIZE][NUM_SRC_FIELDS];
      double ** src_field[MAX_COLLECTION_SIZE];
      for (size_t i = 0; i < collection_size; ++i) {
        for (size_t j = 0; j < NUM_SRC_FIELDS; ++j) {
          src_field_[i][j] = src_field_data[i][j];
        }
        src_field[i] = src_field_[i];
      }
      double src_frac_mask_data
        [2][MAX_COLLECTION_SIZE][NUM_SRC_FIELDS][2] =
        {{{{1,1}}},{{{0.0,1.0}}}};
      double * src_frac_mask_[2][MAX_COLLECTION_SIZE][NUM_SRC_FIELDS];
      double ** src_frac_mask[2][MAX_COLLECTION_SIZE];
      for (size_t t = 0; t < 2; ++t) {
        for (size_t i = 0; i < collection_size; ++i) {
          for (size_t j = 0; j < NUM_SRC_FIELDS; ++j) {
            src_frac_mask_[t][i][j] = src_frac_mask_data[t][i][j];
          }
          src_frac_mask[t][i] = src_frac_mask_[t][i];
        }
      }
      for (size_t t = 0; t < NUM_TESTS_BASIC; ++t) {

        yac_cexchange_raw(
          src_field_id, tgt_field_id, (int)collection_size,
          src_field, src_field_buffer, &send_info, &recv_info, &ierror);

        // compute target field
        double tgt_field_data[MAX_COLLECTION_SIZE][NUM_TGT_CELLS];
        double * tgt_field[MAX_COLLECTION_SIZE];
        for (size_t i = 0; i < collection_size; ++i) {
          for (size_t j = 0; j < NUM_TGT_CELLS; ++j) {
            tgt_field_data[i][j] = -1.0;
          }
          tgt_field[i] = tgt_field_data[i];
        }
        compute_tgt_field(
          src_field_buffer, NULL, (double**)tgt_field, collection_size,
          interp_weights_data);

        // check results
        double ref_tgt_field_data[NUM_TGT_CELLS] =
          {fixed_value,0.25*(2),0.25*(2),
          0.25*(3),0.25*(2+3+4),0.25*(2+4)};
        for (size_t i = 0; i < collection_size; ++i)
          for (size_t j = 0; j < NUM_TGT_CELLS; ++j)
            if (fabs(tgt_field_data[i][j] - ref_tgt_field_data[j]) > tol)
              PUT_ERR("wrong results");
      }

      for (size_t t = 0; t < NUM_TESTS_FRAC; ++t) {

        // exchange source field data and source fractional mask
        yac_cexchange_raw_frac(
          src_field_frac_id, tgt_field_frac_id, (int)collection_size,
          src_field, src_frac_mask[t&1],
          src_field_frac_buffer, src_frac_mask_buffer,
          &send_info, &recv_info, &ierror);

        // compute target field
        double tgt_field_frac_data[MAX_COLLECTION_SIZE][NUM_TGT_CELLS];
        double * tgt_field_frac[MAX_COLLECTION_SIZE];
        for (size_t i = 0; i < collection_size; ++i) {
          for (size_t j = 0; j < NUM_TGT_CELLS; ++j) {
            tgt_field_frac_data[i][j] = -1.0;
          }
          tgt_field_frac[i] = tgt_field_frac_data[i];
        }
        compute_tgt_field(
          src_field_frac_buffer, src_frac_mask_buffer,
          (double**)tgt_field_frac, collection_size, interp_weights_data_frac);

        // check results
        double ref_tgt_field_frac_data[NUM_TESTS_FRAC][NUM_TGT_CELLS] =
          {{fixed_value,0.25*(2),0.25*(2),
            0.25*(3),0.25*(2+3+4),0.25*(2+4)},
          {fixed_value,
            frac_mask_fallback_value,
            frac_mask_fallback_value,
            (0.25*(0.5*3))/((0.25*0.5)/(0.25)),
            (0.25*(0.0*2+0.5*3+1.0*4))/((0.25*(0.0+0.5+1.0))/(0.25+0.25+0.25)),
            (0.25*(0.0*2+1.0*4))/((0.25*(0.0+1.0))/(0.25+0.25))}};
        for (size_t i = 0; i < collection_size; ++i)
          for (size_t j = 0; j < NUM_TGT_CELLS; ++j)
            if (fabs(tgt_field_frac_data[i][j] -
                    ref_tgt_field_frac_data[t&1][j]) > tol)
              PUT_ERR("wrong results");
      }

      for (size_t step = 0; step < NUM_TIMESTEPS; ++step) {

        // exchange full source field to half target field
        yac_cexchange_raw(
          src_field_full_id, tgt_field_half_id, (int)collection_size,
          src_field, src_full2half_field_buffer,
          &send_info, &recv_info, &ierror);

        if ((recv_info == YAC_ACTION_COUPLING) ||
            (recv_info == YAC_ACTION_GET_FOR_RESTART)) {

          // compute target field
          double tgt_field_half_data[MAX_COLLECTION_SIZE][NUM_TGT_CELLS];
          double * tgt_field_half[MAX_COLLECTION_SIZE];
          for (size_t i = 0; i < collection_size; ++i) {
            for (size_t j = 0; j < NUM_TGT_CELLS; ++j) {
              tgt_field_half_data[i][j] = -1.0;
            }
            tgt_field_half[i] = tgt_field_half_data[i];
          }
          compute_tgt_field(
            src_full2half_field_buffer, NULL, (double**)tgt_field_half,
            collection_size, interp_weights_data_full2half);

          // check results
          double ref_tgt_field_half_data[NUM_TGT_CELLS] =
            {-1.0,-1.0,-1.0, -1.0,-1.0,-1.0};
          for (size_t i = 0; i < collection_size; ++i)
            for (size_t j = 0; j < NUM_TGT_CELLS; ++j)
              if (fabs(
                    tgt_field_half_data[i][j] - ref_tgt_field_half_data[j]) > tol)
                PUT_ERR("wrong results");
        }

        // exchange full source field to half target field
        yac_cexchange_raw(
          src_field_half_id, tgt_field_full_id, (int)collection_size,
          src_field, src_half2full_field_buffer,
          &send_info, &recv_info, &ierror);

        if ((recv_info == YAC_ACTION_COUPLING) ||
            (recv_info == YAC_ACTION_GET_FOR_RESTART)) {

          // compute target field
          double tgt_field_full_data[MAX_COLLECTION_SIZE][NUM_TGT_CELLS];
          double * tgt_field_full[MAX_COLLECTION_SIZE];
          for (size_t i = 0; i < collection_size; ++i) {
            for (size_t j = 0; j < NUM_TGT_CELLS; ++j) {
              tgt_field_full_data[i][j] = -1.0;
            }
            tgt_field_full[i] = tgt_field_full_data[i];
          }
          compute_tgt_field(
            src_half2full_field_buffer, NULL, (double**)tgt_field_full,
            collection_size, interp_weights_data_half2full);

          // check results
          double ref_tgt_field_full_data[NUM_TGT_CELLS] =
            {0.25*(1),0.25*(1),fixed_value,
            0.25*(1+3),0.25*(1+3),fixed_value};
          for (size_t i = 0; i < collection_size; ++i)
            for (size_t j = 0; j < NUM_TGT_CELLS; ++j)
              if (fabs(
                    tgt_field_full_data[i][j] - ref_tgt_field_full_data[j]) > tol)
                PUT_ERR("wrong results");
        }

        // exchange full source field to half target field with fractional mask
        yac_cexchange_raw_frac(
          src_field_full_frac_id, tgt_field_half_frac_id, (int)collection_size,
          src_field, src_frac_mask[0], src_full2half_field_buffer,
          src_full2half_frac_mask_buffer, &send_info, &recv_info, &ierror);

        if ((recv_info == YAC_ACTION_COUPLING) ||
            (recv_info == YAC_ACTION_GET_FOR_RESTART)) {

          // compute target field
          double tgt_field_half_frac_data[MAX_COLLECTION_SIZE][NUM_TGT_CELLS];
          double * tgt_field_half_frac[MAX_COLLECTION_SIZE];
          for (size_t i = 0; i < collection_size; ++i) {
            for (size_t j = 0; j < NUM_TGT_CELLS; ++j) {
              tgt_field_half_frac_data[i][j] = -1.0;
            }
            tgt_field_half_frac[i] = tgt_field_half_frac_data[i];
          }
          compute_tgt_field(
            src_full2half_field_buffer, src_full2half_frac_mask_buffer,
            (double**)tgt_field_half_frac, collection_size,
            interp_weights_data_full2half_frac);

          // check results
          double ref_tgt_field_half_frac_data[NUM_TGT_CELLS] =
            {-1.0,-1.0,-1.0, -1.0,-1.0,-1.0};
          for (size_t i = 0; i < collection_size; ++i)
            for (size_t j = 0; j < NUM_TGT_CELLS; ++j)
              if (fabs(
                    tgt_field_half_frac_data[i][j] -
                    ref_tgt_field_half_frac_data[j]) > tol)
                PUT_ERR("wrong results");
        }

        // exchange full source field to half target field with fractional mask
        yac_cexchange_raw_frac(
          src_field_half_frac_id, tgt_field_full_frac_id, (int)collection_size,
          src_field, src_frac_mask[0], src_half2full_field_buffer,
          src_half2full_frac_mask_buffer, &send_info, &recv_info, &ierror);

        if ((recv_info == YAC_ACTION_COUPLING) ||
            (recv_info == YAC_ACTION_GET_FOR_RESTART)) {

          // compute target field
          double tgt_field_full_frac_data[MAX_COLLECTION_SIZE][NUM_TGT_CELLS];
          double * tgt_field_full_frac[MAX_COLLECTION_SIZE];
          for (size_t i = 0; i < collection_size; ++i) {
            for (size_t j = 0; j < NUM_TGT_CELLS; ++j) {
              tgt_field_full_frac_data[i][j] = -1.0;
            }
            tgt_field_full_frac[i] = tgt_field_full_frac_data[i];
          }
          compute_tgt_field(
            src_half2full_field_buffer, src_half2full_frac_mask_buffer,
            (double**)tgt_field_full_frac, collection_size,
            interp_weights_data_half2full_frac);

          // check results
          double ref_tgt_field_full_frac_data[NUM_TGT_CELLS] =
            {0.25*(1),0.25*(1),fixed_value,
            0.25*(1+3),0.25*(1+3),fixed_value};
          for (size_t i = 0; i < collection_size; ++i)
            for (size_t j = 0; j < NUM_TGT_CELLS; ++j)
              if (fabs(
                    tgt_field_full_frac_data[i][j] -
                    ref_tgt_field_full_frac_data[j]) > tol)
                PUT_ERR("wrong results");
        }
      } // steps

      // exchange multi source field data
      double src_field_multi_data
        [MAX_COLLECTION_SIZE][NUM_SRC_FIELDS_MULTI][2] =
          {{{1+1,3+1},{-1-1,-3-1}}};
      double * src_field_multi_[MAX_COLLECTION_SIZE][NUM_SRC_FIELDS_MULTI];
      double ** src_field_multi[MAX_COLLECTION_SIZE];
      for (size_t i = 0; i < collection_size; ++i) {
        for (size_t j = 0; j < NUM_SRC_FIELDS_MULTI; ++j) {
          src_field_multi_[i][j] = src_field_multi_data[i][j];
        }
        src_field_multi[i] = src_field_multi_[i];
      }
      yac_cexchange_raw(
        src_field_multi_id, tgt_field_multi_id, (int)collection_size,
        src_field_multi, src_field_multi_buffer,
        &send_info, &recv_info, &ierror);

      // compute target field
      double tgt_field_multi_data[MAX_COLLECTION_SIZE][NUM_TGT_VERTICES];
      double * tgt_field_multi[MAX_COLLECTION_SIZE];
      for (size_t i = 0; i < collection_size; ++i) {
        for (size_t j = 0; j < NUM_TGT_VERTICES; ++j) {
          tgt_field_multi_data[i][j] = -1.0;
        }
        tgt_field_multi[i] = tgt_field_multi_data[i];
      }
      compute_tgt_field(
        src_field_multi_buffer, NULL, (double**)tgt_field_multi,
        collection_size, interp_weights_data_multi);

      // check results
      double ref_tgt_field_multi_data[NUM_TGT_VERTICES] =
        {fixed_value, fixed_value, fixed_value, fixed_value,
          fixed_value, 1, 2, fixed_value,
          fixed_value, -3, -4, fixed_value};
      for (size_t i = 0; i < collection_size; ++i)
        for (size_t j = 0; j < NUM_TGT_VERTICES; ++j)
          if (fabs(tgt_field_multi_data[i][j] -
                    ref_tgt_field_multi_data[j]) > tol)
            PUT_ERR("wrong results");
      break;
    }
    default: {
      PUT_ERR("ERROR: invalid process type");
      yac_cfinalize();
      return TEST_EXIT_CODE;
    }
  } // role

  // clean-up
  free(src_field_buffer_1d);
  free(src_full2half_field_buffer_1d);
  free(src_half2full_field_buffer_1d);
  free(src_field_frac_buffer_1d);
  free(src_frac_mask_buffer_1d);
  free(src_full2half_frac_mask_buffer_1d);
  free(src_half2full_frac_mask_buffer_1d);
  for (size_t i = 0; i < collection_size; ++i)  {
    free(src_field_buffer[i]);
    free(src_full2half_field_buffer[i]);
    free(src_half2full_field_buffer[i]);
    free(src_field_frac_buffer[i]);
    free(src_frac_mask_buffer[i]);
    free(src_full2half_frac_mask_buffer[i]);
    free(src_half2full_frac_mask_buffer[i]);
  }
  free(src_field_buffer);
  free(src_full2half_field_buffer);
  free(src_half2full_field_buffer);
  free(src_field_frac_buffer);
  free(src_frac_mask_buffer);
  free(src_full2half_frac_mask_buffer);
  free(src_half2full_frac_mask_buffer);
  for (size_t i = 0; i < collection_size; ++i) {
    for (size_t j = 0; j < interp_weights_data_multi.num_src_fields; ++j)
      free(src_field_multi_buffer[i][j]);
    free(src_field_multi_buffer[i]);
  }
  free(src_field_multi_buffer);
  if (is_tgt) {
    interp_weights_data_free(&interp_weights_data);
    interp_weights_data_free(&interp_weights_data_frac);
    interp_weights_data_free(&interp_weights_data_full2half);
    interp_weights_data_free(&interp_weights_data_half2full);
    interp_weights_data_free(&interp_weights_data_full2half_frac);
    interp_weights_data_free(&interp_weights_data_half2full_frac);
    interp_weights_data_free(&interp_weights_data_multi);
  }

  yac_cfinalize();
  return TEST_EXIT_CODE;
}

static void compute_tgt_field(
  double *** src_field_buffer, double *** src_frac_mask_buffer,
  double ** tgt_field, size_t collection_size,
  struct interp_weights_data interp_weights_data) {

  // ignore weights below a certain
  double const wgt_tol = 1e-6;

  // we have to use memcpy to compare against YAC_FRAC_MASK_NO_VALUE,
  // because nan is a valid value for frac_mask_fallback_value and depending
  // on compiler optimisation a comparision agains nan can produce varying
  // results
  int with_frac_mask =
    memcmp(&interp_weights_data.frac_mask_fallback_value,
           &YAC_FRAC_MASK_NO_VALUE, sizeof(YAC_FRAC_MASK_NO_VALUE));

  for (size_t collection_idx = 0; collection_idx < collection_size;
       ++collection_idx) {

    // set fixed targets
    for (size_t i = 0, k = 0; i < interp_weights_data.num_fixed_values; ++i) {

      double fixed_value = interp_weights_data.fixed_values[i];
      size_t num_fixed_tgt = interp_weights_data.num_tgt_per_fixed_value[i];

      for (size_t j = 0; j < num_fixed_tgt; ++j, ++k)
        tgt_field[collection_idx][interp_weights_data.tgt_idx_fixed[k]] =
          fixed_value;
    }

    if (with_frac_mask) {

      // set weighted targets
      for (size_t i = 0, k = 0; i < interp_weights_data.num_wgt_tgt; ++i) {

        double tgt_value = 0.0;
        double frac_weight_sum = 0.0;
        double weight_sum = 0.0;
        size_t num_src = interp_weights_data.num_src_per_tgt[i];

        for (size_t j = 0; j < num_src; ++j, ++k) {
          if (fabs(interp_weights_data.weights[k]) < wgt_tol) continue;
          tgt_value +=
            interp_weights_data.weights[k] *
            src_field_buffer
              [collection_idx]
              [interp_weights_data.src_field_idx[k]]
              [interp_weights_data.src_idx[k]];
          frac_weight_sum +=
            interp_weights_data.weights[k] *
            src_frac_mask_buffer
              [collection_idx]
              [interp_weights_data.src_field_idx[k]]
              [interp_weights_data.src_idx[k]];
          weight_sum += interp_weights_data.weights[k];
        }

        tgt_field[collection_idx][interp_weights_data.wgt_tgt_idx[i]] =
          (fabs(frac_weight_sum) > FRAC_MASK_TOL)?
          interp_weights_data.scaling_factor *
          (tgt_value / frac_weight_sum) * weight_sum +
          interp_weights_data.scaling_summand:
          interp_weights_data.frac_mask_fallback_value;
      }

    } else {

      // set weighted targets
      for (size_t i = 0, k = 0; i < interp_weights_data.num_wgt_tgt; ++i) {

        double tgt_value = 0.0;
        size_t num_src = interp_weights_data.num_src_per_tgt[i];

        for (size_t j = 0; j < num_src; ++j, ++k) {
          if (fabs(interp_weights_data.weights[k]) < wgt_tol) continue;
          tgt_value +=
            interp_weights_data.weights[k] *
            src_field_buffer
              [collection_idx]
              [interp_weights_data.src_field_idx[k]]
              [interp_weights_data.src_idx[k]];
        }

        tgt_field[collection_idx][interp_weights_data.wgt_tgt_idx[i]] =
          interp_weights_data.scaling_factor * tgt_value +
          interp_weights_data.scaling_summand;
      }
    }
  }
}

static void interp_weights_data_free(
  struct interp_weights_data * interp_weights_data) {

  free(interp_weights_data->fixed_values);
  free(interp_weights_data->num_tgt_per_fixed_value);
  free(interp_weights_data->tgt_idx_fixed);
  free(interp_weights_data->wgt_tgt_idx);
  free(interp_weights_data->num_src_per_tgt);
  free(interp_weights_data->weights);
  free(interp_weights_data->src_field_idx);
  free(interp_weights_data->src_idx);
  free(interp_weights_data->src_field_buffer_sizes);
}

static void multi_compute_weights(
  double const tgt_coords[3], int src_cell_id, size_t src_cell_idx,
  int const ** global_results_points, double ** result_weights,
  size_t * result_count, void * user_data) {

  // unused arguments
  (void)(tgt_coords);
  (void)(src_cell_idx);
  (void)(user_data);

  // only the cells in the upper row of the source grid receive their
  // data from the second source field
  int use_second_src_field = src_cell_id >= 2;

  static int results_point;
  static double result_weight;

  results_point = src_cell_id;
  result_weight = 1.0;

  global_results_points[use_second_src_field] = &results_point;
  global_results_points[use_second_src_field^1] = NULL;
  result_weights[use_second_src_field] = &result_weight;
  result_weights[use_second_src_field^1] = NULL;
  result_count[use_second_src_field] = 1;
  result_count[use_second_src_field^1] = 0;
}

static struct interp_weights_data get_interp_weights_data(int field_id) {

  struct interp_weights_data data;

  if (field_id > -1) {

    yac_cget_raw_interp_weights_data(
      field_id,
      &data.frac_mask_fallback_value,
      &data.scaling_factor, &data.scaling_summand,
      &data.num_fixed_values, &data.fixed_values,
      &data.num_tgt_per_fixed_value, &data.tgt_idx_fixed,
      &data.num_wgt_tgt, &data.wgt_tgt_idx, &data.num_src_per_tgt,
      &data.weights, &data.src_field_idx, &data.src_idx,
      &data.num_src_fields, &data.src_field_buffer_sizes);
  } else {
    data.num_src_fields = 0;
  }

  return data;
}
