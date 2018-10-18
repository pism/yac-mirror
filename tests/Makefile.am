test_PROGRAMS_ =                                    \
        test_area.x                                 \
        test_angle.x                                \
        test_bisection.x                            \
        test_cell_bnd_circle.x                      \
        test_cell_search.x                          \
        test_clipping.x                             \
        test_communicator_local.x                   \
        test_compute_overlap_area.x                 \
        test_config_xml.x                           \
        test_dep_list.x                             \
        test_domain.x                               \
        test_events.x                               \
        test_field_interpolation.x                  \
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
        test_interpolation_method_file.x            \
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
        test_sphere_part.x                          \
        test_version.x                              \
        test_point_sphere_part.x                    \
        test_mergesort.x                            \
        test_read_cube_csv.x                        \
        test_generate_cubed_sphere.x

xfail_test_PROGRAMS_ =

if USE_C_NETCDF
test_PROGRAMS_ += test_read_icon.x test_read_mpiom.x \
                  test_read_fesom.x
endif

test_SCRIPTS_ =                                             \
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
        test_def_comps.sh                                   \
        test_def_datetime.sh                                \
        test_def_elements.sh                                \
        test_def_grid.sh                                    \
        test_def_points.sh                                  \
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
        test_couple_config_3_parallel.sh

xfail_test_SCRIPTS_ =                                   \
        test_communicator_local_fail.sh

noinst_PROGRAMS =                                      \
        test_area.x                                    \
        test_angle.x                                   \
        test_bisection.x                               \
        test_cell_bnd_circle.x                         \
        test_cell_search.x                             \
        test_clipping.x                                \
        test_communicator_local.x                      \
        test_communicator_local_fail.x                 \
        test_communicator_mpi.x                        \
        test_compute_overlap_area.x                    \
        test_config_xml.x                              \
        test_def_comps.x                               \
        test_def_datetime.x                            \
        test_def_elements.x                            \
        test_def_grid.x                                \
        test_def_points.x                              \
        test_dep_list.x                                \
        test_domain.x                                  \
        test_events.x                                  \
        test_field_interpolation.x                     \
        test_find_overlap.x                            \
        test_gcxgc.x                                   \
        test_gcxlatc.x                                 \
        test_loncxlatc.x                               \
        test_latcxlatc.x                               \
        test_loncxlonc.x                               \
        test_geometry.x                                \
        test_global_search.x                           \
        test_global_search_parallel.x                  \
        test_global_search_parallel2.x                 \
        test_global_search_parallel3.x                 \
        test_grid.x                                    \
        test_grid_bnd_circle.x                         \
        test_init_final.x                              \
        test_interpolation_method.x                    \
        test_interpolation_method_avg.x                \
        test_interpolation_method_conserv.x            \
        test_interpolation_method_patch.x              \
        test_interpolation_method_patch_smooth.x       \
        test_interpolation_method_spmap.x              \
        test_interpolation_method_nnn.x                \
        test_interpolation_method_hcsbb.x              \
        test_interpolation_method_check.x              \
        test_interpolation_plan.x                      \
        test_interval_tree.x                           \
        test_mask.x                                    \
        test_nnn_search_parallel.x                     \
        test_nnn_search_parallel_2.x                   \
        test_check_overlap.x                           \
        test_patch_recovery.x                          \
        test_partial_areas.x                           \
        test_point_in_cell.x                           \
        test_point_search.x                            \
        test_points.x                                  \
        test_polecover.x                               \
        test_quicksort.x                               \
        test_sphere_part.x                             \
        test_point_sphere_part.x                       \
        test_version.x                                 \
        test_mergesort.x                               \
        test_interpolation_method_parallel.x           \
        test_field_interpolation_parallel.x            \
        test_field_interpolation_parallel2.x           \
        test_field_interpolation_parallel3.x           \
        test_field_interpolation_parallel4.x           \
        test_field_interpolation_parallel5.x           \
        test_field_interpolation_parallel6.x           \
        test_field_interpolation_parallel7.x           \
        test_interpolation_method_conserv_parallel.x   \
        test_interpolation_method_patch_parallel.x     \
        test_interpolation_method_patch_smooth_parallel.x     \
        test_interpolation_method_spmap_parallel.x     \
        test_interpolation_method_nnn_parallel.x       \
        test_couple_config.x                           \
        test_couple_config_2.x                         \
        test_couple_config_3.x                         \
        test_read_cube_csv.x                           \
        test_generate_cubed_sphere.x

if USE_MPI
noinst_PROGRAMS +=                          \
        test_interpolation_method_file.x    \
        test_dummy_coupling.x               \
        test_dummy_coupling_c.x
if USE_C_NETCDF
test_SCRIPTS_ += test_read_icon_parallel.sh
noinst_PROGRAMS += test_read_icon_parallel.x
endif
endif

if USE_C_NETCDF
noinst_PROGRAMS += test_read_icon.x test_read_mpiom.x \
                   test_read_fesom.x
endif

# the following is needed for conditionally compiled programs
EXTRA_DIST = \
    test_dummy_coupling.F90 \
    test_dummy_coupling_c.c

test_area_x_SOURCES = test_area.c tests.c tests.h test_common.c test_common.h

test_angle_x_SOURCES = test_angle.c tests.c tests.h

test_patch_recovery_x_SOURCES = test_patch_recovery.c tests.c tests.h

test_clipping_x_SOURCES = test_clipping.c tests.c tests.h test_common.c test_common.h
test_clipping_x_LDADD = ../contrib/libgridio.a $(LDADD)

test_config_xml_x_SOURCES = test_config_xml.c tests.c tests.h

test_partial_areas_x_SOURCES = test_partial_areas.c tests.c tests.h test_common.c test_common.h

test_bisection_x_SOURCES = test_bisection.c tests.c tests.h

test_point_in_cell_x_SOURCES = test_point_in_cell.c tests.c tests.h test_common.c test_common.h

test_gcxlatc_x_SOURCES = test_gcxlatc.c test_cxc.c test_cxc.h tests.c tests.h

test_gcxgc_x_SOURCES = test_gcxgc.c test_cxc.c test_cxc.h tests.c tests.h

test_latcxlatc_x_SOURCES = test_latcxlatc.c test_cxc.c test_cxc.h tests.c tests.h

test_loncxlatc_x_SOURCES = test_loncxlatc.c test_cxc.c test_cxc.h tests.c tests.h

test_loncxlonc_x_SOURCES = test_loncxlonc.c test_cxc.c test_cxc.h tests.c tests.h

test_mask_x_SOURCES = test_mask.c tests.c tests.h

test_points_x_SOURCES = test_points.c tests.c tests.h test_common.c test_common.h

test_grid_x_SOURCES = test_grid.c tests.c tests.h test_common.c test_common.h

test_dep_list_x_SOURCES = test_dep_list.c tests.c tests.h test_common.c test_common.h

test_polecover_x_SOURCES = test_polecover.c tests.c tests.h

test_def_comps_x_SOURCES = test_def_comps.F90 utest.F90 test_macros.inc

test_def_datetime_x_SOURCES = test_def_datetime.F90 utest.F90 test_macros.inc

test_def_elements_x_SOURCES = test_def_elements.F90 utest.F90 test_macros.inc

test_def_grid_x_SOURCES = test_def_grid.F90 utest.F90 test_macros.inc

test_def_points_x_SOURCES = test_def_points.F90 utest.F90 test_macros.inc

test_init_final_x_SOURCES = test_init_final.F90 utest.F90 test_macros.inc

test_point_search_x_SOURCES = test_point_search.c tests.c tests.h test_common.c test_common.h

test_cell_search_x_SOURCES = test_cell_search.c tests.c tests.h test_common.c test_common.h

test_check_overlap_x_SOURCES = test_check_overlap.c tests.c tests.h test_common.c test_common.h

test_quicksort_x_SOURCES = test_quicksort.c tests.c tests.h

test_version_x_SOURCES = test_version.F90 utest.F90 test_macros.inc

test_communicator_local_x_SOURCES = test_communicator_local.c tests.c tests.h

test_communicator_local_fail_x_SOURCES = test_communicator_local_fail.c tests.c tests.h

test_communicator_mpi_x_SOURCES = test_communicator_mpi.c tests.c tests.h

test_compute_overlap_area_x_SOURCES = test_compute_overlap_area.c tests.c tests.h test_common.c test_common.h

test_domain_x_SOURCES = test_domain.c tests.c tests.h

test_dummy_coupling_c_x_SOURCES = test_dummy_coupling_c.c tests.c tests.h test_common.c test_common.h

test_dummy_coupling_x_SOURCES = test_dummy_coupling.F90 utest.F90 test_macros.inc

test_grid_bnd_circle_x_SOURCES = test_grid_bnd_circle.c tests.c tests.h test_common.c test_common.h

test_global_search_x_SOURCES = test_global_search.c tests.c tests.h

test_read_icon_x_SOURCES = test_read_icon.c tests.c tests.h test_common.c test_common.h
test_read_icon_x_LDADD = ../contrib/libgridio.a $(LDADD) $(NETCDF_C_LIB)

test_read_icon_parallel_x_SOURCES = test_read_icon_parallel.c tests.c tests.h test_common.c test_common.h
test_read_icon_parallel_x_LDADD = ../contrib/libgridio.a $(LDADD) $(NETCDF_C_LIB)

test_read_mpiom_x_SOURCES = test_read_mpiom.c tests.c tests.h test_common.c test_common.h
test_read_mpiom_x_LDADD = ../contrib/libgridio.a $(LDADD) $(NETCDF_C_LIB)

test_read_fesom_x_SOURCES = test_read_fesom.c tests.c tests.h
test_read_fesom_x_LDADD = ../contrib/libgridio.a $(LDADD) $(NETCDF_C_LIB)

test_interpolation_plan_x_SOURCES = test_interpolation_plan.c tests.c tests.h test_common.c test_common.h

test_interpolation_method_x_SOURCES = test_interpolation_method.c tests.c tests.h test_interpolation_method_common.c test_interpolation_method_common.h test_common.c test_common.h

test_interpolation_method_parallel_x_SOURCES = test_interpolation_method_parallel.c tests.c tests.h test_interpolation_method_common.c test_interpolation_method_common.h test_common.c test_common.h

test_field_interpolation_x_SOURCES = test_field_interpolation.c weight_file_common.c weight_file_common.h tests.c tests.h test_common.c test_common.h

test_field_interpolation_parallel_x_SOURCES = test_field_interpolation_parallel.c tests.c tests.h test_common.c test_common.h

test_field_interpolation_parallel2_x_SOURCES = test_field_interpolation_parallel2.c tests.c tests.h test_common.c test_common.h

test_field_interpolation_parallel3_x_SOURCES = test_field_interpolation_parallel3.c tests.c tests.h test_common.c test_common.h

test_sphere_part_x_SOURCES = test_sphere_part.c tests.c tests.h test_common.c test_common.h
test_sphere_part_x_LDADD = ../contrib/libgridio.a $(LDADD) $(NETCDF_C_LIB)

test_point_sphere_part_x_SOURCES = test_point_sphere_part.c tests.c tests.h test_common.c test_common.h

test_field_interpolation_parallel4_x_SOURCES = test_field_interpolation_parallel4.c tests.c tests.h

test_field_interpolation_parallel5_x_SOURCES = test_field_interpolation_parallel5.c weight_file_common.c weight_file_common.h tests.c tests.h

test_field_interpolation_parallel6_x_SOURCES = test_field_interpolation_parallel6.c weight_file_common.c weight_file_common.h tests.c tests.h

test_field_interpolation_parallel7_x_SOURCES = test_field_interpolation_parallel7.c tests.c tests.h test_common.c test_common.h

test_global_search_parallel_x_SOURCES = test_global_search_parallel.c tests.c tests.h

test_global_search_parallel2_x_SOURCES = test_global_search_parallel2.c tests.c tests.h

test_global_search_parallel3_x_SOURCES = test_global_search_parallel3.c tests.c tests.h

test_interpolation_method_avg_x_SOURCES = test_interpolation_method_avg.c tests.c tests.h test_interpolation_method_common.c test_interpolation_method_common.h test_common.c test_common.h

test_interpolation_method_conserv_x_SOURCES = test_interpolation_method_conserv.c tests.c tests.h test_interpolation_method_common.c test_interpolation_method_common.h

test_interpolation_method_file_x_SOURCES = test_interpolation_method_file.c weight_file_common.c weight_file_common.h tests.c tests.h test_interpolation_method_common.c test_interpolation_method_common.h test_common.c test_common.h
test_interpolation_method_file_x_LDADD = $(LDADD)

test_interpolation_method_patch_x_SOURCES = test_interpolation_method_patch.c tests.c tests.h test_interpolation_method_common.c test_interpolation_method_common.h

test_interpolation_method_patch_smooth_x_SOURCES = test_interpolation_method_patch_smooth.c tests.c tests.h test_interpolation_method_common.c test_interpolation_method_common.h

test_interpolation_method_spmap_x_SOURCES = test_interpolation_method_spmap.c tests.c tests.h test_interpolation_method_common.c test_interpolation_method_common.h

test_interpolation_method_conserv_parallel_x_SOURCES = test_interpolation_method_conserv_parallel.c tests.c tests.h test_interpolation_method_common.c test_interpolation_method_common.h

test_interpolation_method_patch_parallel_x_SOURCES = test_interpolation_method_patch_parallel.c tests.c tests.h test_interpolation_method_common.c test_interpolation_method_common.h

test_interpolation_method_patch_smooth_parallel_x_SOURCES = test_interpolation_method_patch_smooth_parallel.c tests.c tests.h test_interpolation_method_common.c test_interpolation_method_common.h

test_interpolation_method_spmap_parallel_x_SOURCES = test_interpolation_method_spmap_parallel.c tests.c tests.h test_interpolation_method_common.c test_interpolation_method_common.h test_common.c test_common.h

test_interpolation_method_nnn_x_SOURCES = test_interpolation_method_nnn.c tests.c tests.h test_interpolation_method_common.c test_interpolation_method_common.h test_common.c test_common.h

test_interpolation_method_hcsbb_x_SOURCES = test_interpolation_method_hcsbb.c tests.c tests.h test_common.c test_common.h test_interpolation_method_common.c test_interpolation_method_common.h

test_interpolation_method_nnn_parallel_x_SOURCES = test_interpolation_method_nnn_parallel.c tests.c tests.h test_interpolation_method_common.c test_interpolation_method_common.h

test_interpolation_method_check_x_SOURCES = test_interpolation_method_check.c tests.c tests.h test_interpolation_method_common.c test_interpolation_method_common.h test_common.c test_common.h

test_geometry_x_SOURCES = test_geometry.c tests.c tests.h

test_interval_tree_x_SOURCES = test_interval_tree.c tests.c tests.h

test_couple_config_x_SOURCES = test_couple_config.c tests.c tests.h

test_couple_config_2_x_SOURCES = test_couple_config_2.c tests.c tests.h test_couple_config_xml_string.h

test_couple_config_3_x_SOURCES = test_couple_config_3.c tests.c tests.h test_couple_config_3_xml_string.h

test_cell_bnd_circle_x_SOURCES = test_cell_bnd_circle.c tests.c tests.h test_common.c test_common.h

test_events_x_SOURCES = test_events.c tests.c tests.h

test_find_overlap_x_SOURCES = test_find_overlap.c tests.c tests.h test_common.c test_common.h

test_mergesort_x_SOURCES = test_mergesort.c tests.c tests.h

test_nnn_search_parallel_x_SOURCES = test_nnn_search_parallel.c tests.c tests.h test_common.c test_common.h

test_nnn_search_parallel_2_x_SOURCES = test_nnn_search_parallel_2.c tests.c tests.h test_common.c test_common.h

test_read_cube_csv_x_SOURCES = test_read_cube_csv.c tests.c tests.h
test_read_cube_csv_x_LDADD = ../contrib/libgridio.a $(LDADD)

test_generate_cubed_sphere_x_SOURCES = test_generate_cubed_sphere.c tests.c tests.h
test_generate_cubed_sphere_x_LDADD = ../contrib/libgridio.a $(LDADD)

AM_CFLAGS = -I$(srcdir)/../src $(NETCDF_C_INCLUDE) \
            -I$(srcdir)/../contrib $(MPI_C_INCLUDE) $(XML2_C_INCLUDE) \
            -I$(srcdir)/../src/xml -I$(srcdir)/../mtime/include

LDADD = ../src/libyac.a ../mtime/libmtime.a $(MPI_C_LIB) $(XML2_C_LIB) -lm $(LAPACK_C_LIB) $(NETCDF_C_LIB)

AM_FCFLAGS = -I../src $(MPI_FC_INCLUDE)

if USE_MPI
AM_FCFLAGS += $(FPP_DEFOPT)USE_MPI
endif

TESTS = $(test_PROGRAMS_) $(test_SCRIPTS_) $(xfail_test_PROGRAMS_) $(xfail_test_SCRIPTS_)

XFAIL_TESTS = $(xfail_test_PROGRAMS_) $(xfail_test_SCRIPTS_)

FCLDADD = ../src/libyac.a ../mtime/libmtime.a $(MPI_FC_LIB) $(XML2_C_LIB) $(LAPACK_C_LIB) $(NETCDF_C_LIB)

test_def_comps.$(OBJEXT): utest.$(OBJEXT)
test_def_comps_x_LDADD = $(FCLDADD)

test_def_elements.$(OBJEXT): utest.$(OBJEXT)
test_def_elements_x_LDADD = $(FCLDADD)

test_def_datetime.$(OBJEXT): utest.$(OBJEXT)
test_def_datetime_x_LDADD = $(FCLDADD)

test_def_grid.$(OBJEXT): utest.$(OBJEXT)
test_def_grid_x_LDADD = $(FCLDADD)

test_def_points.$(OBJEXT): utest.$(OBJEXT)
test_def_points_x_LDADD = $(FCLDADD)

test_init_final.$(OBJEXT): utest.$(OBJEXT)
test_init_final_x_LDADD = $(FCLDADD)

test_version.$(OBJEXT): utest.$(OBJEXT)
test_version_x_LDADD = $(FCLDADD)

test_dummy_coupling.$(OBJEXT): utest.$(OBJEXT)
test_dummy_coupling_x_LDADD = $(FCLDADD)

AUTOMAKE_OPTIONS = color-tests

clean-local:
	-rm -f *.$(FCMODEXT) i.*.L
