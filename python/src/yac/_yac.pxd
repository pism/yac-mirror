# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

# Augmenting declarations for the pure-Python-mode module `_yac.py`.
#
# Cython locates this file by the *full module name* given to --module-name
# (`yac._yac`), not by the basename of _yac.py.  That is why this file lives in
# a `yac/` directory and why the build rules pass `-I <srcdir>/python/src`.
# See core.pxd for the same arrangement around yac.core.

cdef extern from "<mpi.h>" nogil:
  ctypedef struct _mpi_comm_t
  ctypedef _mpi_comm_t* MPI_Comm
  int MPI_Comm_c2f(MPI_Comm)
  MPI_Comm MPI_Comm_f2c(int)
  MPI_Comm MPI_COMM_WORLD

cdef extern from "Python.h":
    int Py_AtExit(void (*)())
    object PyMemoryView_FromMemory(char * mem, Py_ssize_t size, int flags)
    int PyBUF_READ

cdef extern from "yac.h":
  # Import yac_int as an integer type (actual size determined by YAC_INT configuration)
  ctypedef long long yac_int

  cdef const int _LOCATION_CELL "YAC_LOCATION_CELL"
  cdef const int _LOCATION_CORNER "YAC_LOCATION_CORNER"
  cdef const int _LOCATION_EDGE "YAC_LOCATION_EDGE"

  cdef const int _EXCHANGE_TYPE_NONE "YAC_EXCHANGE_TYPE_NONE"
  cdef const int _EXCHANGE_TYPE_SOURCE "YAC_EXCHANGE_TYPE_SOURCE"
  cdef const int _EXCHANGE_TYPE_TARGET "YAC_EXCHANGE_TYPE_TARGET"

  cdef const int _ACTION_NONE "YAC_ACTION_NONE"
  cdef const int _ACTION_REDUCTION "YAC_ACTION_REDUCTION"
  cdef const int _ACTION_COUPLING "YAC_ACTION_COUPLING"
  cdef const int _ACTION_GET_FOR_RESTART "YAC_ACTION_GET_FOR_RESTART"
  cdef const int _ACTION_PUT_FOR_RESTART "YAC_ACTION_PUT_FOR_RESTART"
  cdef const int _ACTION_OUT_OF_BOUND "YAC_ACTION_OUT_OF_BOUND"

  cdef const int _REDUCTION_TIME_NONE "YAC_REDUCTION_TIME_NONE"
  cdef const int _REDUCTION_TIME_ACCUMULATE "YAC_REDUCTION_TIME_ACCUMULATE"
  cdef const int _REDUCTION_TIME_AVERAGE "YAC_REDUCTION_TIME_AVERAGE"
  cdef const int _REDUCTION_TIME_MINIMUM "YAC_REDUCTION_TIME_MINIMUM"
  cdef const int _REDUCTION_TIME_MAXIMUM "YAC_REDUCTION_TIME_MAXIMUM"

  cdef const int _CALENDAR_NOT_SET "YAC_CALENDAR_NOT_SET"
  cdef const int _PROLEPTIC_GREGORIAN "YAC_PROLEPTIC_GREGORIAN"
  cdef const int _YEAR_OF_365_DAYS "YAC_YEAR_OF_365_DAYS"
  cdef const int _YEAR_OF_360_DAYS "YAC_YEAR_OF_360_DAYS"

  cdef const int _TIME_UNIT_MILLISECOND "YAC_TIME_UNIT_MILLISECOND"
  cdef const int _TIME_UNIT_SECOND "YAC_TIME_UNIT_SECOND"
  cdef const int _TIME_UNIT_MINUTE "YAC_TIME_UNIT_MINUTE"
  cdef const int _TIME_UNIT_HOUR "YAC_TIME_UNIT_HOUR"
  cdef const int _TIME_UNIT_DAY "YAC_TIME_UNIT_DAY"
  cdef const int _TIME_UNIT_MONTH "YAC_TIME_UNIT_MONTH"
  cdef const int _TIME_UNIT_YEAR "YAC_TIME_UNIT_YEAR"
  cdef const int _TIME_UNIT_ISO_FORMAT "YAC_TIME_UNIT_ISO_FORMAT"

  cdef const int _AVG_ARITHMETIC "YAC_AVG_ARITHMETIC"
  cdef const int _AVG_DIST "YAC_AVG_DIST"
  cdef const int _AVG_BARY "YAC_AVG_BARY"

  cdef const int _NCC_AVG "YAC_NCC_AVG"
  cdef const int _NCC_DIST "YAC_NCC_DIST"

  cdef const int _NNN_AVG "YAC_NNN_AVG"
  cdef const int _NNN_DIST "YAC_NNN_DIST"
  cdef const int _NNN_GAUSS "YAC_NNN_GAUSS"
  cdef const int _NNN_RBF "YAC_NNN_RBF"

  cdef const int _DNN_AVG "YAC_DNN_AVG"
  cdef const int _DNN_DIST "YAC_DNN_DIST"
  cdef const int _DNN_GAUSS "YAC_DNN_GAUSS"
  cdef const int _DNN_RBF "YAC_DNN_RBF"

  cdef const int _DNN_SEARCH_DISTANCE_FIXED "YAC_DNN_SEARCH_DISTANCE_FIXED"
  cdef const int _DNN_SEARCH_DISTANCE_CELL_AREA "YAC_DNN_SEARCH_DISTANCE_CELL_AREA"

  cdef const int _CONSERV_DESTAREA "YAC_CONSERV_DESTAREA"
  cdef const int _CONSERV_FRACAREA "YAC_CONSERV_FRACAREA"

  cdef const int _SPMAP_AVG "YAC_SPMAP_AVG"
  cdef const int _SPMAP_DIST "YAC_SPMAP_DIST"

  cdef const int _SPMAP_NONE "YAC_SPMAP_NONE"
  cdef const int _SPMAP_SRCAREA "YAC_SPMAP_SRCAREA"
  cdef const int _SPMAP_INVTGTAREA "YAC_SPMAP_INVTGTAREA"
  cdef const int _SPMAP_FRACAREA "YAC_SPMAP_FRACAREA"

  cdef const int _FILE_MISSING_ERROR "YAC_FILE_MISSING_ERROR"
  cdef const int _FILE_MISSING_CONT "YAC_FILE_MISSING_CONT"

  cdef const int _FILE_SUCCESS_STOP "YAC_FILE_SUCCESS_STOP"
  cdef const int _FILE_SUCCESS_CONT "YAC_FILE_SUCCESS_CONT"

  cdef const int _CONFIG_OUTPUT_FORMAT_YAML "YAC_CONFIG_OUTPUT_FORMAT_YAML"
  cdef const int _CONFIG_OUTPUT_FORMAT_JSON "YAC_CONFIG_OUTPUT_FORMAT_JSON"

  cdef const int _CONFIG_OUTPUT_SYNC_LOC_DEF_COMP "YAC_CONFIG_OUTPUT_SYNC_LOC_DEF_COMP"
  cdef const int _CONFIG_OUTPUT_SYNC_LOC_SYNC_DEF "YAC_CONFIG_OUTPUT_SYNC_LOC_SYNC_DEF"
  cdef const int _CONFIG_OUTPUT_SYNC_LOC_ENDDEF "YAC_CONFIG_OUTPUT_SYNC_LOC_ENDDEF"

  cdef const int _WGT_ON_EXISTING_ERROR "YAC_WGT_ON_EXISTING_ERROR"
  cdef const int _WGT_ON_EXISTING_KEEP "YAC_WGT_ON_EXISTING_KEEP"
  cdef const int _WGT_ON_EXISTING_OVERWRITE "YAC_WGT_ON_EXISTING_OVERWRITE"

  void yac_cinit ()
  void yac_cinit_instance ( int * yac_instance_id )
  void yac_cinit_comm (MPI_Comm comm )
  void yac_cinit_comm_instance (MPI_Comm comm, int * yac_instance_id )
  int yac_cget_default_instance_id()
  int yac_cdefault_instance_defined()
  void yac_ccleanup_instance (int yac_instance_id)
  void yac_cdef_comp_instance ( int yac_instance_id,
                                const char * comp_name,
                                int * comp_id )
  void yac_cdef_comps_instance ( int yac_instance_id,
                                 const char ** comp_names,
                                 int num_comps,
                                 int * comp_ids )
  void yac_cpredef_comp_instance ( int yac_instance_id,
                                   const char * comp_name,
                                   int * comp_id )
  void yac_cget_comp_comm ( int comp_id, MPI_Comm* comp_comm )
  void yac_cdef_datetime_instance ( int yac_instance_id,
                                       const char * start_datetime,
                                       const char * end_datetime )
  void yac_cget_comps_comm_instance( int yac_instance_id,
                                     const char ** comp_names,
                                     int num_comps,
                                     MPI_Comm * comps_comm)
  void yac_cdef_calendar ( int calendar )
  int yac_cget_calendar ( )
  void yac_cenddef_instance ( int yac_instance_id )
  int yac_cget_nbr_comps_instance ( int yac_instance_id )
  int yac_cget_nbr_grids_instance ( int yac_instance_id )
  int yac_cget_comp_nbr_grids_instance ( int yac_instance_id, const char* comp_name )
  int yac_cget_nbr_fields_instance ( int yac_instance_id, const char * comp_name,
                                     const char* grid_name)
  void yac_cget_comp_names_instance ( int yac_instance_id, int nbr_comps,
                                      const char ** comp_names )
  void yac_cget_grid_names_instance ( int yac_instance_id, int nbr_grids,
                                      const char ** grid_names )
  void yac_cget_comp_grid_names_instance ( int yac_instance_id, const char* comp_name,
                                           int nbr_grids, const char ** grid_names )
  void yac_cget_field_names_instance ( int yac_instance_id, const char* comp_name,
                                       const char* grid_name,
                                       int nbr_fields, const char ** field_names )
  int yac_cget_comp_id_instance ( int yac_instance_id,
                                  const char* comp_name )
  int yac_cget_grid_id ( const char* grid_name )
  int yac_cget_points_id ( int grid_id,
                           int location,
                           const char* point_name )
  int yac_cget_mask_id ( int grid_id,
                         int location,
                         const char* mask_name )
  int yac_cget_field_is_defined_instance ( int yac_instance_id, const char* comp_name,
                                           const char* grid_name,
                                           const char* field_name )
  int yac_cget_field_id_instance ( int yac_instance_id, const char* comp_name,
                                   const char* grid_name,
                                   const char * field_name )
  const char* yac_cget_field_timestep_instance ( int yac_instance_id, const char* comp_name,
                                                 const char* grid_name,
                                                 const char * field_name )
  int yac_cget_field_role_instance ( int yac_instance_id, const char* comp_name,
                                     const char* grid_name, const char* field_name )
  void yac_cget_field_source_instance ( int yac_instance_id, const char* tgt_comp_name,
                                        const char* tgt_grid_name, const char* tgt_field_name,
                                        const char** src_comp_name, const char** src_grid_name,
                                        const char** src_field_name)
  void yac_cenable_field_frac_mask_instance ( int yac_instance_id,
                                              const char* comp_name,
                                              const char* grid_name,
                                              const char * field_name,
                                              double frac_mask_fallback_value)
  int yac_cget_field_collection_size_instance ( int yac_instance_id,
                                                const char* comp_name,
                                                const char* grid_name,
                                                const char * field_name )
  double yac_cget_field_frac_mask_fallback_value_instance ( int yac_instance_id,
                                                            const char* comp_name,
                                                            const char* grid_name,
                                                            const char * field_name )
  void yac_cdef_component_metadata_instance ( int yac_instance_id,
                                              const char* comp_name,
                                              const char* metadata)
  void yac_cdef_grid_metadata_instance ( int yac_instance_id,
                                         const char* grid_name,
                                         const char* metadata)
  void yac_cdef_field_metadata_instance ( int yac_instance_id,
                                          const char* comp_name,
                                          const char* grid_name,
                                          const char* field_name,
                                          const char* metadata)
  const char* yac_cget_component_metadata_instance(int yac_instance_id,
                                                   const char* comp_name)
  const char* yac_cget_grid_metadata_instance(int yac_instance_id,
                                              const char* grid_name)
  const char* yac_cget_field_metadata_instance(int yac_instance_id,
                                               const char* comp_name,
                                               const char* grid_name,
                                               const char* field_name)
  char * yac_cget_start_datetime_instance ( int yac_instance_id )
  char * yac_cget_end_datetime_instance ( int yac_instance_id )
  char * yac_cget_version ()
  const char * yac_cget_mpi_handshake_group_name ()
  void yac_cdef_grid_reg2d ( const char * grid_name,
                             int nbr_vertices[2],
                             int cyclic[2],
                             double *x_vertices,
                             double *y_vertices,
                             int *grid_id)
  void yac_cdef_points_reg2d_named ( const int grid_id,
                                     int nbr_points[2],
                                     const int location,
                                     const double *x_points,
                                     const double *y_points,
                                     const char * name,
                                     int *point_id )
  void yac_cdef_grid_reg2d_rot ( const char * grid_name,
                                 int nbr_vertices[2],
                                 int cyclic[2],
                                 double *x_vertices,
                                 double *y_vertices,
                                 double x_north_pole,
                                 double y_north_pole,
                                 int *grid_id)
  void yac_cdef_points_reg2d_rot_named ( const int grid_id,
                                         int nbr_points[2],
                                         const int location,
                                         const double *x_points,
                                         const double *y_points,
                                         double x_north_pole,
                                         double y_north_pole,
                                         const char * name,
                                         int *point_id )
  void yac_cdef_grid_curve2d ( const char * grid_name,
                               int nbr_vertices[2],
                               int cyclic[2],
                               double *x_vertices,
                               double *y_vertices,
                               int *grid_id)
  void yac_cdef_points_curve2d_named ( const int grid_id,
                                       int nbr_points[2],
                                       const int location,
                                       const double *x_points,
                                       const double *y_points,
                                       const char * name,
                                       int *point_id )
  void yac_cdef_grid_cloud ( const char * grid_name,
                             int nbr_points,
                             double *x_points,
                             double *y_points,
                             int *grid_id)
  void yac_cdef_grid_unstruct ( const char * grid_name,
                                int nbr_vertices,
                                int nbr_cells,
                                int *num_vertices_per_cell,
                                double *x_vertices,
                                double *y_vertices,
                                int *cell_to_vertex,
                                int *grid_id)
  void yac_cdef_grid_unstruct_ll ( const char * grid_name,
                                   int nbr_vertices,
                                   int nbr_cells,
                                   int *num_vertices_per_cell,
                                   double *x_vertices,
                                   double *y_vertices,
                                   int *cell_to_vertex,
                                   int *grid_id)
  void yac_cdef_grid_unstruct_edge ( const char * grid_name,
                                     int nbr_vertices,
                                     int nbr_cells,
                                     int nbr_edges,
                                     int *num_edges_per_cell,
                                     double *x_vertices,
                                     double *y_vertices,
                                     int *cell_to_edge,
                                     int *edge_to_vertex,
                                     int *grid_id)
  void yac_cdef_grid_unstruct_edge_ll ( const char * grid_name,
                                        int nbr_vertices,
                                        int nbr_cells,
                                        int nbr_edges,
                                        int *num_edges_per_cell,
                                        double *x_vertices,
                                        double *y_vertices,
                                        int *cell_to_edge,
                                        int *edge_to_vertex,
                                        int *grid_id)
  void yac_cdef_points_unstruct_named ( const int grid_id,
                                        const int nbr_points,
                                        const int location,
                                        const double *x_points,
                                        const double *y_points,
                                        const char * name,
                                        int *point_id )
  void yac_cset_global_index_yac_int ( const yac_int * global_index,
                                       int location,
                                       int grid_id)
  void yac_cdef_field ( const char * field_name,
                        const int component_id,
                        const int * point_ids,
                        const int num_pointsets,
                        int collection_size,
                        const char* timestep,
                        int timeunit,
                        int * field_id )
  void yac_cdef_field_mask ( const char * field_name,
                             const int component_id,
                             const int * point_ids,
                             const int * mask_ids,
                             const int num_pointsets,
                             int collection_size,
                             const char* timestep,
                             int timeunit,
                             int * field_id )
  void yac_csync_def_instance ( int yac_instance_id )
  void yac_csync_def_comps_instance ( int yac_instance_id,
                                      const char ** comp_names,
                                      int num_comp_names )
  void yac_cget_ext_couple_config(int * ext_couple_config_id)
  void yac_cset_ext_couple_config_weight_file(int ext_couple_config_id,
                                              const char * weight_file)
  void yac_cset_ext_couple_config_weight_file_on_existing(
      int ext_couple_config_id, int weight_file_on_existing)
  void yac_cset_ext_couple_config_mapping_side(int ext_couple_config_id,
                                               int mapping_side)
  void yac_cset_ext_couple_config_scale_factor(int ext_couple_config_id,
                                               double scale_factor)
  void yac_cset_ext_couple_config_scale_summand(int ext_couple_config_id,
                                                double scale_summand)
  void yac_cset_ext_couple_config_src_mask_names(
      int ext_couple_config_id, size_t num_src_mask_names,
      const char * const * src_mask_names)
  void yac_cset_ext_couple_config_tgt_mask_name(
      int ext_couple_config_id, const char * tgt_mask_name)
  void yac_cset_ext_couple_config_yaxt_exchanger_name(
      int ext_couple_config_id, const char * yaxt_exchanger_name)
  void yac_cset_ext_couple_config_collection_selection(
      int ext_couple_config_id,
      int collection_size,
      const int * collection_indices);
  void yac_cset_ext_couple_config_use_raw_exchange(
      int ext_couple_config_id, int use_raw_exchange);
  void yac_cfree_ext_couple_config(int ext_couple_config_id)
  void yac_cdef_couple_custom_instance(int yac_instance_id,
                                       const char * src_comp_name,
                                       const char * src_grid_name,
                                       const char * src_field_name,
                                       const char * tgt_comp_name,
                                       const char * tgt_grid_name,
                                       const char * tgt_field_name,
                                       const char * coupling_timestep,
                                       int time_unit, int time_reduction,
                                       int interp_stack_config_id,
                                       int src_lag, int tgt_lag,
                                       int ext_couple_config_id)
  void yac_cget_ ( const int field_id,
                   const int collection_size,
                   double *recv_field,
                   int    *info,
                   int    *ierror ) nogil
  void yac_cget_async_ ( const int field_id,
                         const int collection_size,
                         double *recv_field,
                         int    *info,
                         int    *ierror )
  void yac_cput_ ( const int field_id,
                   const int collection_size,
                   double * send_field,
                   int *info,
                   int *ierror ) nogil
  void yac_cput_frac_ ( const int field_id,
                        const int collection_size,
                        double *send_field,
                        double *send_frac_mask,
                        int    *info,
                        int    *ierr ) nogil
  void yac_ccheck_src_field_buffer_size ( int field_id,
                                          int collection_size,
                                          int src_field_buffer_size )
  void yac_cget_raw_ ( const int field_id,
                       const int collection_size,
                       double *src_field_buffer,
                       int *info,
                       int *ierror ) nogil
  void yac_cget_raw_async_ ( const int field_id,
                             const int collection_size,
                             double *src_field_buffer,
                             int *info,
                             int *ierror )
  void yac_cget_raw_frac_ ( const int field_id,
                            const int collection_size,
                            double *src_field_buffer,
                            double *src_frac_mask_buffer,
                            int *info,
                            int *ierror ) nogil
  void yac_cget_raw_frac_async_ ( const int field_id,
                                  const int collection_size,
                                  double *src_field_buffer,
                                  double *src_frac_mask_buffer,
                                  int *info,
                                  int *ierror )
  void yac_cexchange_ ( const int send_field_id,
                        const int recv_field_id,
                        const int collection_size,
                        double *send_field ,
                        double *recv_field,
                        int    *send_info,
                        int    *recv_info,
                        int    *ierror ) nogil
  void yac_cexchange_frac_ ( const int send_field_id,
                             const int recv_field_id,
                             const int collection_size,
                             double *send_field,
                             double *send_frac_mask,
                             double *recv_field,
                             int    *send_info,
                             int    *recv_info,
                             int    *ierror ) nogil
  void yac_ctest ( int field_id, int * flag )
  void yac_cwait ( int field_id ) nogil
  void yac_cupdate( int field_id )
  const char* yac_cget_field_name_from_field_id ( int field_id )
  const char* yac_cget_component_name_from_field_id ( int field_id )
  const char* yac_cget_grid_name_from_field_id ( int field_id )
  int yac_cget_role_from_field_id ( int field_id )
  const char* yac_cget_timestep_from_field_id ( int field_id )
  size_t yac_cget_grid_size ( int location, int grid_id )
  size_t yac_cget_points_size ( int points_id  )
  int yac_cget_collection_size_from_field_id ( const int field_id )
  const char* yac_cget_field_datetime(int field_id)
  void yac_cget_interp_stack_config(int * interp_stack_config_id)
  void yac_cadd_interp_stack_config_average(
  int interp_stack_config_id, int reduction_type, int partial_coverage)
  void yac_cadd_interp_stack_config_ncc(
  int interp_stack_config_id, int weight_type, int partial_coverage)
  void yac_cadd_interp_stack_config_nnn(int interp_stack_config_id, int type,
                                        size_t n,
                                        double max_search_distance,
                                        double scale)
  void yac_cadd_interp_stack_config_dnn(int interp_stack_config_id, int type,
                                        int search_distance_type,
                                        double search_distance,
                                        double scale)
  void yac_cadd_interp_stack_config_rbf(int interp_stack_config_id,
                                        size_t n,
                                        double max_search_distance,
                                        double scale)
  void yac_cadd_interp_stack_config_conservative(
      int interp_stack_config_id, int order, int enforced_conserv,
      int partial_coverage, int normalisation)
  void yac_cadd_interp_stack_config_spmap(
      int interp_stack_config_id, double spread_distance,
      double max_search_distance, int weight_type, int scale_type,
      double src_sphere_radius, char * src_filename,
      char * src_varname, int src_min_global_id,
      double tgt_sphere_radius, char * tgt_filename,
      char * tgt_varname, int tgt_min_global_id)
  void yac_cadd_interp_stack_config_hcsbb(int interp_stack_config_id)
  void yac_cadd_interp_stack_config_user_file_2(
      int interp_stack_config_id, char * filename,
      int on_missing_file, int on_success)
  void yac_cadd_interp_stack_config_fixed(
      int interp_stack_config_id, double value)
  void yac_cadd_interp_stack_config_check(
      int interp_stack_config_id, char * constructor_key, char * do_search_key)
  void yac_cadd_interp_stack_config_creep(
      int interp_stack_config_id, int creep_distance)
  void yac_cget_interp_stack_config_from_string_yaml(char * interp_stack_config,
                                                     int * interp_stack_config_id)
  void yac_cget_interp_stack_config_from_string_json(char * interp_stack_config,
                                                     int * interp_stack_config_id)
  void yac_cfree_interp_stack_config(int interp_stack_config_id)
  void yac_cset_core_mask ( const int * is_core,
                            int location,
                            int grid_id)
  void yac_cset_mask ( const int * is_valid,
                       int points_id )
  void yac_cdef_mask_named ( const int grid_id,
                             const int nbr_points,
                             const int location,
                             const int * is_valid,
                             const char * name,
                             int *mask_id )
  void yac_cfinalize()
  ctypedef void (*yac_abort_func)(MPI_Comm comm, const char *msg,
                                  const char *source, int line) except *
  void yac_set_abort_handler(yac_abort_func custom_abort)
  yac_abort_func yac_get_abort_handler()
  void yac_abort_with_handler(yac_abort_func handler,
                              const char *msg, const char *source,
                              int line)
  void yac_cread_config_yaml_instance( int yac_instance_id,
                                       const char * yaml_file)
  void yac_cget_action( int field_id, int* action)
  void yac_cset_config_output_file_instance( int yac_instance_id,
                                             const char * filename,
                                             int fileformat,
                                             int sync_location,
                                             int include_definitions);
  void yac_cset_grid_output_file_instance( int yac_instance_id,
                                           const char * gridname,
                                           const char * filename);
  void yac_cset_grids_output_file_instance( int yac_instance_id,
                                            const char * filename);
  void yac_cset_coordinates_check_instance( int yac_instance_id,
                                            int apply_check);
  void yac_cset_coordinates_mismatch_is_fatal_instance(int yac_instance_id,
                                                       int is_fatal);
  void yac_ccompute_grid_cell_areas(int grid_id, double* cell_areas);
  void yac_cget_raw_interp_weights_data ( const int field_id,
                                          double * frac_mask_fallback_value,
                                          double * scaling_factor,
                                          double * scaling_summand,
                                          size_t * num_fixed_values,
                                          double ** fixed_values,
                                          size_t ** num_tgt_per_fixed_value,
                                          size_t ** tgt_idx_fixed,
                                          size_t * num_wgt_tgt,
                                          size_t ** wgt_tgt_idx,
                                          size_t ** num_src_per_tgt,
                                          double ** weights,
                                          size_t ** src_field_idx,
                                          size_t ** src_idx,
                                          size_t * num_src_fields,
                                          size_t ** src_field_buffer_sizes );
  void yac_cget_raw_interp_weights_data_csr ( const int field_id,
                                              double * frac_mask_fallback_value,
                                              double * scaling_factor,
                                              double * scaling_summand,
                                              size_t * num_fixed_values,
                                              double ** fixed_values,
                                              size_t ** num_tgt_per_fixed_value,
                                              size_t ** tgt_idx_fixed,
                                              size_t ** src_indptr,
                                              double ** weights,
                                              size_t ** src_field_idx,
                                              size_t ** src_idx,
                                              size_t * num_src_fields,
                                              size_t ** src_field_buffer_sizes );


# helper functions for py interface (not in yac_interface.h)
cdef extern void yac_cget_comp_size_c2py(int comp_id, int* size)
cdef extern void yac_cget_comp_rank_c2py(int comp_id, int* rank)
cdef extern void yac_cget_instance_size_c2py(int comp_id, int* size)
cdef extern void yac_cget_instance_rank_c2py(int comp_id, int* rank)
