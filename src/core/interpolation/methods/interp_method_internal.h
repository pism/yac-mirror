// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef INTERP_METHOD_INTERNAL_H
#define INTERP_METHOD_INTERNAL_H

#include "interpolation/methods/interp_method.h"
#include "grids/dist_grid_internal.h"
#include "interpolation/interp_grid_internal.h"
#include "interpolation/interp_weights_internal.h"

struct interp_method_vtable {

  size_t (*do_search)( // returns number of target points interpolated by
                       // this method
    struct interp_method * method,       // pointer to interpolation method
    struct yac_interp_grid * grid,       // interpolation grid
    size_t * tgt_points,                 // local indices for target points
                                         // that are to be interpolated
                                         // (do_search has to reorder entries,
                                         //  such that all target points
                                         //  interpolated by this method are at
                                         //  the front of the array
    size_t count,                        // number of target points to be
                                         // interpolated
    struct yac_interp_weights * weights, // interpolation weights
    int * interpolation_complete);       // if != 0, do not do any
                                         // interpolation
                                         // set to 1 if remaining interpolation
                                         // stack is not supposed to compute any
                                         // more weights
  void (*delete)(struct interp_method * method);
};

struct interp_method {

  struct interp_method_vtable *vtable;
};

// Validation macros for interpolation methods

#define CHECK_SRC_FIELD_COUNT_NONZERO(INTERP_GRID, ROUTINE_NAME) \
  YAC_ASSERT_F( \
    yac_interp_grid_get_num_src_fields(INTERP_GRID) != 0, \
    "ERROR(" #ROUTINE_NAME "): Number of source fields is 0. " \
    "(source grid: %s; target grid: %s)", \
    yac_interp_grid_get_src_grid_name(INTERP_GRID), \
    yac_interp_grid_get_tgt_grid_name(INTERP_GRID))

#define CHECK_SRC_FIELD_COUNT_SINGLE(INTERP_GRID, ROUTINE_NAME) \
  YAC_ASSERT_F( \
    yac_interp_grid_get_num_src_fields(INTERP_GRID) == 1, \
    "ERROR(" #ROUTINE_NAME "): Invalid number of source fields. " \
    "Got %zu, expected 1. " \
    "(source grid: %s; source field location: %s; target grid: %s; " \
    "target field location: %s)", \
    yac_interp_grid_get_num_src_fields(INTERP_GRID), \
    yac_interp_grid_get_src_grid_name(INTERP_GRID), \
    yac_loc2str(yac_interp_grid_get_src_field_location(INTERP_GRID, 0)), \
    yac_interp_grid_get_tgt_grid_name(INTERP_GRID), \
    yac_loc2str(yac_interp_grid_get_tgt_field_location(INTERP_GRID)))

#define CHECK_SRC_FIELD_LOCATION_CORNER_OR_CELL(INTERP_GRID, ROUTINE_NAME) \
  YAC_ASSERT_F( \
    (yac_interp_grid_get_src_field_location(INTERP_GRID, 0) == YAC_LOC_CORNER) || \
    (yac_interp_grid_get_src_field_location(INTERP_GRID, 0) == YAC_LOC_CELL), \
    "ERROR(" #ROUTINE_NAME "): This interpolation method only supports source " \
    "fields defined as CORNER or CELL (source grid: %s; source field " \
    "location: %s; target grid: %s; target field location: %s)", \
    yac_interp_grid_get_src_grid_name(INTERP_GRID), \
    yac_loc2str(yac_interp_grid_get_src_field_location(INTERP_GRID, 0)), \
    yac_interp_grid_get_tgt_grid_name(INTERP_GRID), \
    yac_loc2str(yac_interp_grid_get_tgt_field_location(INTERP_GRID)))

#define CHECK_SRC_FIELD_LOCATION_CELL(INTERP_GRID, ROUTINE_NAME) \
  YAC_ASSERT_F( \
    yac_interp_grid_get_src_field_location(INTERP_GRID, 0) == YAC_LOC_CELL, \
    "ERROR(" #ROUTINE_NAME "): This interpolation method only supports source " \
    "fields defined as CELL (source grid: %s; source field location: %s; " \
    "target grid: %s; target field location: %s)", \
    yac_interp_grid_get_src_grid_name(INTERP_GRID), \
    yac_loc2str(yac_interp_grid_get_src_field_location(INTERP_GRID, 0)), \
    yac_interp_grid_get_tgt_grid_name(INTERP_GRID), \
    yac_loc2str(yac_interp_grid_get_tgt_field_location(INTERP_GRID)))

#define CHECK_TGT_FIELD_LOCATION_CELL(INTERP_GRID, ROUTINE_NAME) \
  YAC_ASSERT_F( \
    yac_interp_grid_get_tgt_field_location(INTERP_GRID) == YAC_LOC_CELL, \
    "ERROR(" #ROUTINE_NAME "): This interpolation method only supports target " \
    "fields defined as CELL (source grid: %s; source field location: %s; " \
    "target grid: %s; target field location: %s)", \
    yac_interp_grid_get_src_grid_name(INTERP_GRID), \
    yac_loc2str(yac_interp_grid_get_src_field_location(INTERP_GRID, 0)), \
    yac_interp_grid_get_tgt_grid_name(INTERP_GRID), \
    yac_loc2str(yac_interp_grid_get_tgt_field_location(INTERP_GRID)))

#endif // INTERP_METHOD_INTERNAL_H
