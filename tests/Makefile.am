test_PROGRAMS_ =                                    \
        test_area.x                                 \
        test_angle.x                                \
        test_bisection.x                            \
        test_cell_bnd_circle.x                      \
        test_cell_search.x                          \
        test_clipping.x                             \
        test_communicator_local.x                   \
        test_compute_overlap_area.x                 \
        test_dep_list.x                             \
        test_domain.x                               \
        test_events.x                               \
        test_find_overlap.x                         \
        test_gcxgc.x                                \
        test_gcxlatc.x                              \
        test_loncxlatc.x                            \
        test_latcxlatc.x                            \
        test_loncxlonc.x                            \
        test_geometry.x                             \
        test_global_search.x                        \
        test_grid.x                                 \
        test_grid_bnd_circle.x                      \
        test_interpolation_method.x                 \
        test_interpolation_method_avg.x             \
        test_interpolation_method_conserv.x         \
        test_interpolation_method_patch.x           \
        test_interpolation_method_patch_smooth.x    \
        test_interpolation_method_spmap.x           \
        test_interpolation_method_nnn.x             \
        test_interpolation_method_hcsbb.x           \
        test_interpolation_method_check.x           \
        test_interpolation_plan.x                   \
        test_interval_tree.x                        \
        test_mask.x                                 \
        test_check_overlap.x                        \
        test_patch_recovery.x                       \
        test_partial_areas.x                        \
        test_point_in_cell.x                        \
        test_point_search.x                         \
        test_points.x                               \
        test_polecover.x                            \
        test_quicksort.x                            \
        test_point_sphere_part.x                    \
        test_mergesort.x                            \
        test_read_cube_csv.x                        \
        test_generate_cubed_sphere.x                \
        test_def_datetime.x                         \
        test_def_comps.x                            \
        test_def_elements.x                         \
        test_def_grid.x                             \
        test_def_points.x

xfail_test_PROGRAMS_ =

# Build test programs:
check_PROGRAMS = $(test_PROGRAMS_) $(xfail_test_PROGRAMS_)

test_SCRIPTS_ =                                             \
        test_sphere_part.sh                                 \
        test_config_xml.sh                                  \
        test_version.sh                                     \
        test_field_interpolation.sh                         \
        test_interpolation_method_file.sh                   \
        test_global_search_parallel.sh                      \
        test_global_search_parallel2.sh                     \
        test_global_search_parallel3.sh                     \
        test_init_final.sh                                  \
        test_interpolation_method_parallel.sh               \
        test_field_interpolation_parallel.sh                \
        test_field_interpolation_parallel2.sh               \
        test_field_interpolation_parallel3.sh               \
        test_field_interpolation_parallel4.sh               \
        test_field_interpolation_parallel5.sh               \
        test_field_interpolation_parallel6.sh               \
        test_field_interpolation_parallel7.sh               \
        test_dummy_coupling.sh                              \
        test_dummy_coupling_c.sh                            \
        test_communicator_mpi.sh                            \
        test_interpolation_method_conserv_parallel.sh       \
        test_interpolation_method_patch_parallel.sh         \
        test_interpolation_method_patch_smooth_parallel.sh  \
        test_interpolation_method_spmap_parallel.sh         \
        test_interpolation_method_nnn_parallel.sh           \
        test_nnn_search_parallel.sh                         \
        test_nnn_search_parallel_2.sh                       \
        test_couple_config_parallel.sh                      \
        test_couple_config_2_parallel.sh                    \
        test_couple_config_3_parallel.sh                    \
        test_read_icon.sh                                   \
        test_read_fesom.sh                                  \
        test_read_mpiom.sh                                  \
        test_read_icon_parallel.sh

xfail_test_SCRIPTS_ =                   \
        test_communicator_local_fail.sh

# Build programs associated with test scripts:
check_PROGRAMS +=                                         \
        test_version.x                                    \
        test_init_final.x                                 \
        test_communicator_local_fail.x

if XML_ENABLED
check_PROGRAMS +=                                         \
        test_config_xml.x
endif

if NETCDF_ENABLED
check_PROGRAMS +=                                         \
        test_field_interpolation.x                        \
        test_interpolation_method_file.x                  \
        test_sphere_part.x                                \
        test_read_icon.x                                  \
        test_read_fesom.x                                 \
        test_read_mpiom.x
endif

if MPI_ENABLED
check_PROGRAMS +=                                         \
        test_global_search_parallel.x                     \
        test_global_search_parallel2.x                    \
        test_global_search_parallel3.x                    \
        test_interpolation_method_parallel.x              \
        test_field_interpolation_parallel.x               \
        test_field_interpolation_parallel2.x              \
        test_field_interpolation_parallel3.x              \
        test_field_interpolation_parallel4.x              \
        test_communicator_mpi.x                           \
        test_interpolation_method_conserv_parallel.x      \
        test_interpolation_method_patch_parallel.x        \
        test_interpolation_method_patch_smooth_parallel.x \
        test_interpolation_method_spmap_parallel.x        \
        test_interpolation_method_nnn_parallel.x          \
        test_nnn_search_parallel.x                        \
        test_nnn_search_parallel_2.x

if XML_ENABLED
check_PROGRAMS +=                                         \
        test_couple_config.x                              \
        test_couple_config_2.x                            \
        test_couple_config_3.x                            \
        test_dummy_coupling.x                             \
        test_dummy_coupling_c.x
endif

if NETCDF_ENABLED
check_PROGRAMS +=                                         \
        test_field_interpolation_parallel5.x              \
        test_field_interpolation_parallel6.x              \
        test_field_interpolation_parallel7.x              \
        test_read_icon_parallel.x
endif
endif

TESTS = $(test_PROGRAMS_) $(test_SCRIPTS_) $(xfail_test_PROGRAMS_) $(xfail_test_SCRIPTS_)
XFAIL_TESTS = $(xfail_test_PROGRAMS_) $(xfail_test_SCRIPTS_)

AM_CFLAGS = -I$(srcdir)/../src $(NETCDF_C_INCLUDE) \
            -I$(srcdir)/../contrib $(MPI_C_INCLUDE) $(XML2_C_INCLUDE) \
            -I$(srcdir)/../src/xml $(MTIME_C_INCLUDE)

AM_FCFLAGS = -I../src $(MPI_FC_INCLUDE)

if MPI_ENABLED
AM_FCFLAGS += $(FPP_DEFOPT)YAC_MPI_ENABLED
endif

LDADD = ../src/libyac.a $(LIBM) $(MTIME_C_LIB) $(MPI_C_LIB) $(XML2_C_LIB) $(LAPACK_LIB) $(NETCDF_C_LIB)

FCLDADD = ../src/libyac.a $(MTIME_C_LIB) $(MPI_FC_LIB) $(XML2_C_LIB) $(LAPACK_LIB) $(NETCDF_C_LIB)

if FORTRAN_MOD_UC
utest_mod = UTEST.$(FCMODEXT)
else
utest_mod = utest.$(FCMODEXT)
endif

$(utest_mod): utest.$(OBJEXT)
	@if test ! -f $@; then rm -f $<; $(MAKE) $<; fi

test_area_x_SOURCES = test_area.c tests.c test_common.c

test_angle_x_SOURCES = test_angle.c tests.c

test_bisection_x_SOURCES = test_bisection.c tests.c

test_cell_bnd_circle_x_SOURCES = test_cell_bnd_circle.c tests.c test_common.c

test_cell_search_x_SOURCES = test_cell_search.c tests.c test_common.c

test_clipping_x_SOURCES = test_clipping.c tests.c test_common.c
test_clipping_x_LDADD = ../contrib/libgridio.a $(LDADD)

test_communicator_local_x_SOURCES = test_communicator_local.c tests.c

test_compute_overlap_area_x_SOURCES = test_compute_overlap_area.c tests.c test_common.c

test_config_xml_x_SOURCES = test_config_xml.c tests.c

test_dep_list_x_SOURCES = test_dep_list.c tests.c test_common.c

test_domain_x_SOURCES = test_domain.c tests.c

test_events_x_SOURCES = test_events.c tests.c tests.h

test_field_interpolation_x_SOURCES = test_field_interpolation.c weight_file_common.c tests.c test_common.c

test_find_overlap_x_SOURCES = test_find_overlap.c tests.c test_common.c

test_gcxgc_x_SOURCES = test_gcxgc.c test_cxc.c tests.c

test_gcxlatc_x_SOURCES = test_gcxlatc.c test_cxc.c tests.c

test_loncxlatc_x_SOURCES = test_loncxlatc.c test_cxc.c tests.c

test_latcxlatc_x_SOURCES = test_latcxlatc.c test_cxc.c tests.c

test_loncxlonc_x_SOURCES = test_loncxlonc.c test_cxc.c tests.c

test_geometry_x_SOURCES = test_geometry.c tests.c

test_global_search_x_SOURCES = test_global_search.c tests.c

test_grid_x_SOURCES = test_grid.c tests.c test_common.c

test_grid_bnd_circle_x_SOURCES = test_grid_bnd_circle.c tests.c test_common.c

test_interpolation_method_x_SOURCES = test_interpolation_method.c tests.c test_interpolation_method_common.c test_common.c

test_interpolation_method_avg_x_SOURCES = test_interpolation_method_avg.c tests.c test_interpolation_method_common.c test_common.c

test_interpolation_method_conserv_x_SOURCES = test_interpolation_method_conserv.c tests.c test_interpolation_method_common.c

test_interpolation_method_file_x_SOURCES = test_interpolation_method_file.c weight_file_common.c tests.c test_interpolation_method_common.c test_common.c

test_interpolation_method_patch_x_SOURCES = test_interpolation_method_patch.c tests.c test_interpolation_method_common.c

test_interpolation_method_patch_smooth_x_SOURCES = test_interpolation_method_patch_smooth.c tests.c test_interpolation_method_common.c

test_interpolation_method_spmap_x_SOURCES = test_interpolation_method_spmap.c tests.c test_interpolation_method_common.c

test_interpolation_method_nnn_x_SOURCES = test_interpolation_method_nnn.c tests.c test_interpolation_method_common.c test_common.c

test_interpolation_method_hcsbb_x_SOURCES = test_interpolation_method_hcsbb.c tests.c test_common.c test_interpolation_method_common.c

test_interpolation_method_check_x_SOURCES = test_interpolation_method_check.c tests.c test_interpolation_method_common.c test_common.c

test_interpolation_plan_x_SOURCES = test_interpolation_plan.c tests.c test_common.c

test_interval_tree_x_SOURCES = test_interval_tree.c tests.c

test_mask_x_SOURCES = test_mask.c tests.c

test_check_overlap_x_SOURCES = test_check_overlap.c tests.c test_common.c

test_patch_recovery_x_SOURCES = test_patch_recovery.c tests.c

test_partial_areas_x_SOURCES = test_partial_areas.c tests.c test_common.c

test_point_in_cell_x_SOURCES = test_point_in_cell.c tests.c test_common.c

test_point_search_x_SOURCES = test_point_search.c tests.c test_common.c

test_points_x_SOURCES = test_points.c tests.c test_common.c

test_polecover_x_SOURCES = test_polecover.c tests.c

test_quicksort_x_SOURCES = test_quicksort.c tests.c

test_sphere_part_x_SOURCES = test_sphere_part.c tests.c test_common.c
test_sphere_part_x_LDADD = ../contrib/libgridio.a $(LDADD)

test_version_x_SOURCES = test_version.F90 utest.F90
test_version.$(OBJEXT): test_macros.inc $(utest_mod)
test_version_x_LDADD = $(FCLDADD)

test_point_sphere_part_x_SOURCES = test_point_sphere_part.c tests.c test_common.c

test_mergesort_x_SOURCES = test_mergesort.c tests.c

test_read_cube_csv_x_SOURCES = test_read_cube_csv.c tests.c
test_read_cube_csv_x_LDADD = ../contrib/libgridio.a $(LDADD)

test_generate_cubed_sphere_x_SOURCES = test_generate_cubed_sphere.c tests.c
test_generate_cubed_sphere_x_LDADD = ../contrib/libgridio.a $(LDADD)

test_read_icon_x_SOURCES = test_read_icon.c tests.c test_common.c
test_read_icon_x_LDADD = ../contrib/libgridio.a $(LDADD)

test_read_mpiom_x_SOURCES = test_read_mpiom.c tests.c test_common.c
test_read_mpiom_x_LDADD = ../contrib/libgridio.a $(LDADD)

test_read_fesom_x_SOURCES = test_read_fesom.c tests.c
test_read_fesom_x_LDADD = ../contrib/libgridio.a $(LDADD)

test_global_search_parallel_x_SOURCES = test_global_search_parallel.c tests.c

test_global_search_parallel2_x_SOURCES = test_global_search_parallel2.c tests.c

test_global_search_parallel3_x_SOURCES = test_global_search_parallel3.c tests.c

test_init_final_x_SOURCES = test_init_final.F90 utest.F90
test_init_final.$(OBJEXT): test_macros.inc $(utest_mod)
test_init_final_x_LDADD = $(FCLDADD)

test_interpolation_method_parallel_x_SOURCES = test_interpolation_method_parallel.c tests.c test_interpolation_method_common.c test_common.c

test_field_interpolation_parallel_x_SOURCES = test_field_interpolation_parallel.c tests.c test_common.c

test_field_interpolation_parallel2_x_SOURCES = test_field_interpolation_parallel2.c tests.c test_common.c

test_field_interpolation_parallel3_x_SOURCES = test_field_interpolation_parallel3.c tests.c test_common.c

test_field_interpolation_parallel4_x_SOURCES = test_field_interpolation_parallel4.c tests.c

test_field_interpolation_parallel5_x_SOURCES = test_field_interpolation_parallel5.c weight_file_common.c tests.c

test_field_interpolation_parallel6_x_SOURCES = test_field_interpolation_parallel6.c weight_file_common.c tests.c

test_field_interpolation_parallel7_x_SOURCES = test_field_interpolation_parallel7.c tests.c test_common.c

test_def_comps_x_SOURCES = test_def_comps.F90 utest.F90
test_def_comps.$(OBJEXT): test_macros.inc $(utest_mod)
test_def_comps_x_LDADD = $(FCLDADD)

test_def_datetime_x_SOURCES = test_def_datetime.F90 utest.F90
test_def_datetime.$(OBJEXT): test_macros.inc $(utest_mod)
test_def_datetime_x_LDADD = $(FCLDADD)

test_def_elements_x_SOURCES = test_def_elements.F90 utest.F90
test_def_elements.$(OBJEXT): test_macros.inc $(utest_mod)
test_def_elements_x_LDADD = $(FCLDADD)

test_def_grid_x_SOURCES = test_def_grid.F90 utest.F90
test_def_grid.$(OBJEXT): test_macros.inc $(utest_mod)
test_def_grid_x_LDADD = $(FCLDADD)

test_def_points_x_SOURCES = test_def_points.F90 utest.F90
test_def_points.$(OBJEXT): test_macros.inc $(utest_mod)
test_def_points_x_LDADD = $(FCLDADD)

test_dummy_coupling_x_SOURCES = test_dummy_coupling.F90 utest.F90
test_dummy_coupling.$(OBJEXT): test_macros.inc $(utest_mod)
test_dummy_coupling_x_LDADD = $(FCLDADD)

test_dummy_coupling_c_x_SOURCES = test_dummy_coupling_c.c tests.c test_common.c

test_communicator_mpi_x_SOURCES = test_communicator_mpi.c tests.c

test_interpolation_method_conserv_parallel_x_SOURCES = test_interpolation_method_conserv_parallel.c tests.c test_interpolation_method_common.c

test_interpolation_method_patch_parallel_x_SOURCES = test_interpolation_method_patch_parallel.c tests.c test_interpolation_method_common.c

test_interpolation_method_patch_smooth_parallel_x_SOURCES = test_interpolation_method_patch_smooth_parallel.c tests.c test_interpolation_method_common.c

test_interpolation_method_spmap_parallel_x_SOURCES = test_interpolation_method_spmap_parallel.c tests.c test_interpolation_method_common.c test_common.c

test_interpolation_method_nnn_parallel_x_SOURCES = test_interpolation_method_nnn_parallel.c tests.c test_interpolation_method_common.c

test_nnn_search_parallel_x_SOURCES = test_nnn_search_parallel.c tests.c test_common.c

test_nnn_search_parallel_2_x_SOURCES = test_nnn_search_parallel_2.c tests.c test_common.c

test_couple_config_x_SOURCES = test_couple_config.c tests.c

test_couple_config_2_x_SOURCES = test_couple_config_2.c tests.c

test_couple_config_3_x_SOURCES = test_couple_config_3.c tests.c

test_communicator_local_fail_x_SOURCES = test_communicator_local_fail.c tests.c

test_read_icon_parallel_x_SOURCES = test_read_icon_parallel.c tests.c test_common.c
test_read_icon_parallel_x_LDADD = ../contrib/libgridio.a $(LDADD)

AUTOMAKE_OPTIONS = color-tests serial-tests

clean-local:
	-rm -f *.$(FCMODEXT) i.*.L
