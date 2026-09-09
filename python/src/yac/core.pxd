# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

# Augmenting declarations for the pure-Python-mode module `core.py`.
#
# Cython locates this file by the *full module name* given to --module-name
# (`yac.core`), not by the basename of core.py.  That is why this file lives in
# a `yac/` directory and why the build rules pass `-I <srcdir>/python/src`.
#
# Everything declared here is merged into the `yac.core` module, so the
# `cpdef enum`s below remain importable from Python exactly as they were when
# the declarations and the implementation lived together in core.pyx.

cdef extern from "Python.h":
    int Py_AtExit(void (*)())
    object PyMemoryView_FromMemory(char * mem, Py_ssize_t size, int flags)
    int PyBUF_READ
    int PyBUF_WRITE

cdef extern from "<mpi.h>" nogil:
    ctypedef void* MPI_Comm
    MPI_Comm MPI_Comm_f2c(int)
    MPI_Comm MPI_COMM_WORLD
    MPI_Comm MPI_COMM_NULL

cdef extern from *:
    """
#ifdef HAVE_CONFIG_H
#include "config.h"
#endif"""

cdef extern from "yac_core.h" nogil:
    char * yac_get_core_version()

    ctypedef int yac_int;  ### using int here is ok. In the C-File the actual typedef is used
    ctypedef double(*yac_coordinate_pointer)[3];

    cpdef enum yac_location:
        YAC_LOC_CELL
        YAC_LOC_CORNER
        YAC_LOC_EDGE
        YAC_LOC_UNDEFINED

    cpdef enum yac_interp_avg_weight_type:
        YAC_INTERP_AVG_ARITHMETIC
        YAC_INTERP_AVG_DIST
        YAC_INTERP_AVG_BARY
    cdef yac_interp_avg_weight_type YAC_INTERP_AVG_WEIGHT_TYPE_DEFAULT
    cdef int YAC_INTERP_AVG_PARTIAL_COVERAGE_DEFAULT

    cpdef enum yac_interp_ncc_weight_type:
        YAC_INTERP_NCC_AVG
        YAC_INTERP_NCC_DIST
    cdef yac_interp_ncc_weight_type YAC_INTERP_NCC_WEIGHT_TYPE_DEFAULT
    cdef int YAC_INTERP_NCC_PARTIAL_COVERAGE_DEFAULT

    cpdef enum yac_interp_dnn_weight_type:
        YAC_INTERP_DNN_WEIGHT_AVG
        YAC_INTERP_DNN_WEIGHT_DIST
        YAC_INTERP_DNN_WEIGHT_GAUSS
        YAC_INTERP_DNN_WEIGHT_RBF
    cpdef enum yac_interp_dnn_search_distance_type:
        YAC_INTERP_DNN_SEARCH_DISTANCE_FIXED
        YAC_INTERP_DNN_SEARCH_DISTANCE_CELL_AREA
    cdef yac_interp_dnn_weight_type YAC_INTERP_DNN_WEIGHT_DEFAULT
    cdef yac_interp_dnn_search_distance_type YAC_INTERP_DNN_SEARCH_DISTANCE_TYPE_DEFAULT
    cdef double YAC_INTERP_DNN_SEARCH_DISTANCE_DEFAULT
    cdef double YAC_INTERP_DNN_SCALE_DEFAULT

    cpdef enum yac_interp_method_conserv_normalisation:
        YAC_INTERP_CONSERV_DESTAREA
        YAC_INTERP_CONSERV_FRACAREA
    cdef int YAC_INTERP_CONSERV_ORDER_DEFAULT
    cdef int YAC_INTERP_CONSERV_ENFORCED_CONSERV_DEFAULT
    cdef int YAC_INTERP_CONSERV_PARTIAL_COVERAGE_DEFAULT
    cdef yac_interp_method_conserv_normalisation YAC_INTERP_CONSERV_NORMALISATION_DEFAULT

    cpdef enum yac_interp_spmap_weight_type:
        YAC_INTERP_SPMAP_AVG
        YAC_INTERP_SPMAP_DIST
    cpdef enum yac_interp_spmap_scale_type:
        YAC_INTERP_SPMAP_NONE
        YAC_INTERP_SPMAP_SRCAREA
        YAC_INTERP_SPMAP_INVTGTAREA
        YAC_INTERP_SPMAP_FRACAREA
    cpdef enum yac_interp_spmap_cell_area_provider:
        YAC_INTERP_SPMAP_CELL_AREA_FILE
        YAC_INTERP_SPMAP_CELL_AREA_YAC
    cdef double YAC_INTERP_SPMAP_SPREAD_DISTANCE_DEFAULT
    cdef double YAC_INTERP_SPMAP_MAX_SEARCH_DISTANCE_DEFAULT
    cdef yac_interp_spmap_weight_type YAC_INTERP_SPMAP_WEIGHTED_DEFAULT
    cdef yac_interp_spmap_scale_type YAC_INTERP_SPMAP_SCALE_TYPE_DEFAULT
    cdef double YAC_INTERP_SPMAP_SPHERE_RADIUS_DEFAULT
    cdef const char* YAC_INTERP_SPMAP_FILENAME_DEFAULT
    cdef const char* YAC_INTERP_SPMAP_VARNAME_DEFAULT
    cdef int YAC_INTERP_SPMAP_MIN_GLOBAL_ID_DEFAULT

    cpdef enum yac_interp_nnn_weight_type:
        YAC_INTERP_NNN_AVG #< average of n source points
        YAC_INTERP_NNN_DIST #< distance weighted average of n source points
        YAC_INTERP_NNN_GAUSS #< distance with Gauss weights of n source points
        YAC_INTERP_NNN_RBF #< radial basis functions
        YAC_INTERP_NNN_ZERO #< all weights are set to zero
    cdef yac_interp_nnn_weight_type YAC_INTERP_NNN_WEIGHTED_DEFAULT
    cdef int YAC_INTERP_NNN_N_DEFAULT
    cdef double YAC_INTERP_NNN_MAX_SEARCH_DISTANCE_DEFAULT
    cdef double YAC_INTERP_NNN_GAUSS_SCALE_DEFAULT
    cdef int YAC_INTERP_RBF_N_DEFAULT
    cdef double YAC_INTERP_RBF_MAX_SEARCH_DISTANCE_DEFAULT
    cdef double YAC_INTERP_RBF_SCALE_DEFAULT
    cdef int YAC_INTERP_RBF_KERNEL_DEFAULT

    cpdef enum yac_interp_file_on_missing_file:
        YAC_INTERP_FILE_MISSING_ERROR
        YAC_INTERP_FILE_MISSING_CONT
    cpdef enum yac_interp_file_on_success:
        YAC_INTERP_FILE_SUCCESS_STOP
        YAC_INTERP_FILE_SUCCESS_CONT
    cdef yac_interp_file_on_missing_file YAC_INTERP_FILE_ON_MISSING_FILE_DEFAULT
    cdef yac_interp_file_on_success YAC_INTERP_FILE_ON_SUCCESS_DEFAULT

    cdef const char* YAC_INTERP_CHECK_CONSTRUCTOR_KEY_DEFAULT
    cdef const char* YAC_INTERP_CHECK_DO_SEARCH_KEY_DEFAULT

    cdef int YAC_INTERP_CREEP_DISTANCE_DEFAULT

    struct yac_basic_grid_data:
        yac_int * cell_ids;
        yac_int * vertex_ids;
        yac_int * edge_ids;
        int * core_cell_mask;
        int * core_vertex_mask;
        int * core_edge_mask;

    struct yac_basic_grid:
        pass
    yac_basic_grid_data * yac_basic_grid_get_data(
        yac_basic_grid * grid);
    struct yac_interp_field:
        yac_location location
        size_t coordinates_idx
        size_t masks_idx
    void yac_basic_grid_to_file_parallel(
        yac_basic_grid * grid,
        const char * filename,
        MPI_Comm comm)
    const char * yac_basic_grid_get_name(yac_basic_grid * grid);
    size_t yac_basic_grid_get_data_size(yac_basic_grid * grid, yac_location location);
    void yac_basic_grid_delete(yac_basic_grid * grid);
    size_t yac_basic_grid_add_coordinates(
        yac_basic_grid * grid, yac_location location,
        yac_coordinate_pointer coordinates, size_t count);
    size_t yac_basic_grid_add_mask(
        yac_basic_grid * grid, yac_location location,
        const int * mask, size_t count, const char * mask_name);
    yac_basic_grid * yac_basic_grid_reg_2d_new(
        const char * name, size_t nbr_vertices[2], int cyclic[2],
        double *lon_vertices, double *lat_vertices)
    yac_basic_grid * yac_basic_grid_empty_new(const char* name)
    yac_basic_grid * yac_basic_grid_unstruct_new(
        const char * name, size_t nbr_vertices, size_t nbr_cells,
        int *num_vertices_per_cell, double *x_vertices, double *y_vertices,
        int *cell_to_vertex);
    yac_basic_grid * yac_basic_grid_unstruct_ll_new(
        const char * name, size_t nbr_vertices, size_t nbr_cells,
        int *num_vertices_per_cell, double *x_vertices, double *y_vertices,
        int *cell_to_vertex);
    yac_basic_grid * yac_basic_grid_unstruct_edge_new(
        const char * name, size_t nbr_vertices, size_t nbr_cells, size_t nbr_edges,
        int *num_edges_per_cell, double *x_vertices, double *y_vertices,
        int *cell_to_edge, int *edge_to_vertex);
    yac_basic_grid * yac_basic_grid_unstruct_edge_ll_new(
        const char * name, size_t nbr_vertices, size_t nbr_cells, size_t nbr_edges,
        int *num_edges_per_cell, double *x_vertices, double *y_vertices,
        int *cell_to_edge, int *edge_to_vertex);
    int yac_basic_grid_check_coordinates(
        yac_basic_grid * grid, int is_fatal);

    struct yac_dist_grid_pair:
        pass
    yac_dist_grid_pair * yac_dist_grid_pair_new(
        yac_basic_grid * grid_a, yac_basic_grid * grid_b,
        MPI_Comm comm);
    void yac_dist_grid_pair_delete(yac_dist_grid_pair * grid_pair);

    struct yac_interp_grid:
        pass
    yac_interp_grid * yac_interp_grid_new(
        yac_dist_grid_pair * grid_pair,
        const char * src_grid_name, const char * tgt_grid_name,
        size_t num_src_fields, const yac_interp_field * src_fields,
        const yac_interp_field tgt_field);
    void yac_interp_grid_delete(yac_interp_grid * interp_grid);

    struct interp_method:
        pass
    yac_interp_weights * yac_interp_method_do_search(
        interp_method ** method, yac_interp_grid * grid);
    void yac_interp_method_delete(interp_method ** method);

    struct yac_interp_stack_config:
        pass
    struct yac_interp_method:
        pass
    yac_interp_stack_config * yac_interp_stack_config_new();
    void yac_interp_stack_config_delete(
        yac_interp_stack_config * interp_stack_config);
    interp_method ** yac_interp_stack_config_generate(
        yac_interp_stack_config * interp_stack);
    ### Interpolations:
    void yac_interp_stack_config_add_average(
        yac_interp_stack_config * interp_stack_config,
        yac_interp_avg_weight_type reduction_type, int partial_coverage);
    void yac_interp_stack_config_add_ncc(
        yac_interp_stack_config * interp_stack_config,
        yac_interp_ncc_weight_type type, int partial_coverage);
    void yac_interp_stack_config_add_dnn(
        yac_interp_stack_config * interp_stack_config,
        yac_interp_dnn_weight_type type,
        yac_interp_dnn_search_distance_type search_distance_type,
        double search_distance, double scale);
    void yac_interp_stack_config_add_nnn(
        yac_interp_stack_config * interp_stack_config,
        yac_interp_nnn_weight_type type, size_t n,
        double max_search_distance, double scale);
    void yac_interp_stack_config_add_conservative(
        yac_interp_stack_config * interp_stack_config,
        int order, int enforced_conserv, int partial_coverage,
        yac_interp_method_conserv_normalisation normalisation);
    void yac_interp_stack_config_add_spmap(
        yac_interp_stack_config * interp_stack_config,
        double spread_distance, double max_search_distance,
        yac_interp_spmap_weight_type weight_type,
        yac_interp_spmap_scale_type scale_type,
        double src_sphere_radius, const char * src_filename,
        const char * src_varname, int src_min_global_id,
        double tgt_sphere_radius, const char * tgt_filename,
        const char * tgt_varname, int tgt_min_global_id);
    void yac_interp_stack_config_add_fixed(
        yac_interp_stack_config * interp_stack_config, double value);
    void yac_interp_stack_config_add_user_file(
        yac_interp_stack_config * interp_stack_config,
        const char * filename, yac_interp_file_on_missing_file on_missing_file,
        yac_interp_file_on_success on_success);
    void yac_interp_stack_config_add_check(
        yac_interp_stack_config * interp_stack_config,
        const char * constructor_key, const char * do_search_key);
    void yac_interp_stack_config_add_hcsbb(
        yac_interp_stack_config * interp_stack_config);
    void yac_interp_stack_config_add_rbf(
        yac_interp_stack_config * interp_stack_config,
        size_t n, double max_search_distance, double scale);
    void yac_interp_stack_config_add_creep(
        yac_interp_stack_config * interp_stack_config, int creep_distance);

    struct yac_interp_method_config:
        pass
    yac_interp_method_config * yac_interp_method_config_default_from_name_new(
        const char * method_name);
    void yac_interp_method_config_delete(
        yac_interp_method_config * config);
    void yac_interp_stack_config_add(
        yac_interp_stack_config * interp_stack_config,
        yac_interp_method_config * method_config);
    void yac_interp_method_config_set_param_str(
        yac_interp_method_config * config,
        const char * path, const char * value);
    void yac_interp_method_config_set_param_int(
        yac_interp_method_config * config,
        const char * path, int value);
    void yac_interp_method_config_set_param_dble(
        yac_interp_method_config * config,
        const char * path, double value);
    int yac_interp_method_config_get_param_int(
        const yac_interp_method_config * config,
        const char * path);
    double yac_interp_method_config_get_param_dble(
        const yac_interp_method_config * config,
        const char * path);
    char * yac_interp_method_config_get_param_str(
        const yac_interp_method_config * config,
        const char * path);
    size_t yac_interp_method_config_get_list_size(
        const yac_interp_method_config * config,
        const char * path);
    size_t yac_interp_method_config_append_list_element(
        yac_interp_method_config * config,
        const char * path);

    struct yac_interpolation:
        pass
    void yac_interpolation_execute_frac(
        yac_interpolation * interp, double *** src_fields,
        double *** src_frac_masks, double ** tgt_field);
    void yac_interpolation_execute_put_frac(
        yac_interpolation * interp, double *** src_fields, double *** src_frac_masks);
    int yac_interpolation_execute_put_test(yac_interpolation * interp);
    void yac_interpolation_execute_get_async(
        yac_interpolation * interp, double ** tgt_field);
    int yac_interpolation_execute_get_test(yac_interpolation * interp);

    struct yac_collection_selection:
        pass
    yac_collection_selection * yac_collection_selection_new(
        size_t collection_size, const size_t * selection_indices);
    void yac_collection_selection_delete(
        yac_collection_selection * collection_selection);

    cpdef enum yac_interp_weights_reorder_type:
        YAC_MAPPING_ON_SRC
        YAC_MAPPING_ON_TGT
    struct yac_interpolation_gen_config:
        pass
    yac_interpolation_gen_config * yac_interpolation_gen_config_new();
    void yac_interpolation_gen_config_delete(yac_interpolation_gen_config * config);
    void yac_interpolation_gen_config_set_reorder(yac_interpolation_gen_config * config, yac_interp_weights_reorder_type reorder)
    void yac_interpolation_gen_config_set_collection_size(yac_interpolation_gen_config * config, size_t collection_size);
    void yac_interpolation_gen_config_set_collection_selection(
        yac_interpolation_gen_config * config,
        const yac_collection_selection * collection_selection);
    void yac_interpolation_gen_config_set_frac_mask_fallback_value(
        yac_interpolation_gen_config * config,
        double frac_mask_fallback_value);
    void yac_interpolation_gen_config_set_scaling_factor(
        yac_interpolation_gen_config * config, double scaling_factor);
    void yac_interpolation_gen_config_set_scaling_summand(
        yac_interpolation_gen_config * config, double scaling_summand);
    void yac_interpolation_gen_config_set_yaxt_exchanger_name(
        yac_interpolation_gen_config * config, const char * name);

    struct yac_interp_weights:
        pass
    cpdef enum yac_weight_file_on_existing:
        YAC_WEIGHT_FILE_ERROR
        YAC_WEIGHT_FILE_KEEP
        YAC_WEIGHT_FILE_OVERWRITE
        YAC_WEIGHT_FILE_UNDEFINED
    void yac_interp_weights_write_to_file(
        yac_interp_weights * weights, const char * filename,
        const char * src_grid_name, const char * tgt_grid_name,
        size_t src_grid_size, size_t tgt_grid_size,
        yac_weight_file_on_existing on_existing);
    yac_interpolation *  yac_interp_weights_get_interpolation_ext(
        const yac_interp_weights * weights,
        const yac_interpolation_gen_config * interp_gen_config,
        int is_source, int is_target);

    void yac_yaxt_init(MPI_Comm comm);
    void yac_mpi_init();
    void yac_mpi_finalize();

    void yac_get_io_ranks(
        MPI_Comm comm, int * io_rank_idx, int ** io_ranks, int * num_io_ranks);

cdef extern from * nogil:
    """
#ifndef YAC_UTILS_ENABLED
// we cannot link libyac_utils.a so we define the function here
#include "yac_assert.h"
void yac_read_icon_basic_grid_parallel_2(
    const char * filename, const char * gridname, MPI_Comm comm,
    struct yac_basic_grid ** basic_grid, size_t * cell_coordinate_idx,
    int ** cell_mask) {
        die("To read an ICON grid YAC must be configured with --enable-utils.");
}
struct yac_basic_grid * yac_read_scrip_basic_grid(
    const char * grid_filename, const char * mask_filename,
      const char * grid_name, int valid_mask_value, const char * name,
      int use_ll_edges, size_t * cell_coord_idx,
      size_t ** duplicated_cell_idx, yac_int ** orig_cell_global_ids,
      size_t * nbr_duplicated_cells) {
          die("To read a SCRIP grid YAC must be configured with --enable-utils.");
          return NULL;
}
#else
      #include "yac_utils.h"
#endif
    """
    void yac_read_icon_basic_grid_parallel_2(
        const char * filename, const char * gridname, MPI_Comm comm,
        yac_basic_grid ** basic_grid, size_t * cell_coordinate_idx,
        int ** cell_mask)

    yac_basic_grid * yac_read_scrip_basic_grid(
        const char * grid_filename, const char * mask_filename,
        const char * grid_name, int valid_mask_value, const char * name,
        int use_ll_edges, size_t * cell_coord_idx,
        size_t ** duplicated_cell_idx, yac_int ** orig_cell_global_ids,
        size_t * nbr_duplicated_cells);
