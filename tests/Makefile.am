test_PROGRAMS_ =                                    \
        test_angle.x                                \
        test_area.x                                 \
        test_bisection.x                            \
        test_cell_bnd_circle.x                      \
        test_cell_search.x                          \
        test_check_overlap.x                        \
        test_clipping.x                             \
        test_communicator_local.x                   \
        test_compute_overlap_area.x                 \
        test_dep_list.x                             \
        test_dist_grid_utils.x                      \
        test_domain.x                               \
        test_events.x                               \
        test_find_overlap.x                         \
        test_gcxgc.x                                \
        test_gcxlatc.x                              \
        test_generate_cubed_sphere.x                \
        test_geometry.x                             \
        test_global_search.x                        \
        test_grid.x                                 \
        test_grid_bnd_circle.x                      \
        test_interpolation.x                        \
        test_interpolation_method.x                 \
        test_interpolation_method_avg.x             \
        test_interpolation_method_check.x           \
        test_interpolation_method_conserv.x         \
        test_interpolation_method_hcsbb.x           \
        test_interpolation_method_nnn.x             \
        test_interpolation_method_patch.x           \
        test_interpolation_method_patch_smooth.x    \
        test_interpolation_method_spmap.x           \
        test_interpolation_plan.x                   \
        test_interval_tree.x                        \
        test_latcxlatc.x                            \
        test_loncxlatc.x                            \
        test_loncxlonc.x                            \
        test_mask.x                                 \
        test_mergesort.x                            \
        test_partial_areas.x                        \
        test_patch_recovery.x                       \
        test_point_in_cell.x                        \
        test_point_search.x                         \
        test_point_sphere_part.x                    \
        test_points.x                               \
        test_polecover.x                            \
        test_quicksort.x                            \
        test_read_cube_csv.x

xfail_test_PROGRAMS_ =

# Build test programs:
check_PROGRAMS = $(test_PROGRAMS_) $(xfail_test_PROGRAMS_)

test_SCRIPTS_ =                                             \
        test_communicator_mpi.sh                            \
        test_config_xml.sh                                  \
        test_couple_config_parallel1.sh                     \
        test_couple_config_parallel2.sh                     \
        test_couple_config_parallel3.sh                     \
        test_def_comps.sh                                   \
        test_def_datetime.sh                                \
        test_def_elements.sh                                \
        test_def_grid.sh                                    \
        test_def_points.sh                                  \
        test_dist_grid_pair_parallel.sh                     \
        test_interp_grid_parallel.sh                        \
        test_interp_method_parallel.sh                      \
        test_interp_method_avg_parallel.sh                  \
        test_interp_method_nnn_parallel.sh                  \
        test_interp_method_nnn_parallel2.sh                 \
        test_interp_weights_parallel.sh                     \
        test_dummy_coupling.sh                              \
        test_dummy_coupling_c.sh                            \
        test_field_interpolation.sh                         \
        test_field_interpolation_parallel1.sh               \
        test_field_interpolation_parallel2.sh               \
        test_field_interpolation_parallel3.sh               \
        test_field_interpolation_parallel4.sh               \
        test_field_interpolation_parallel5.sh               \
        test_field_interpolation_parallel6.sh               \
        test_field_interpolation_parallel7.sh               \
        test_global_search_parallel1.sh                     \
        test_global_search_parallel2.sh                     \
        test_global_search_parallel3.sh                     \
        test_init_final.sh                                  \
        test_interpolation_method_conserv_parallel.sh       \
        test_interpolation_method_file.sh                   \
        test_interpolation_method_nnn_parallel.sh           \
        test_interpolation_method_parallel.sh               \
        test_interpolation_method_patch_parallel.sh         \
        test_interpolation_method_patch_smooth_parallel.sh  \
        test_interpolation_method_spmap_parallel.sh         \
        test_nnn_search_parallel1.sh                        \
        test_nnn_search_parallel2.sh                        \
        test_read_fesom.sh                                  \
        test_read_icon.sh                                   \
        test_read_icon_parallel.sh                          \
        test_read_mpiom.sh                                  \
        test_sphere_part.sh                                 \
        test_version.sh

xfail_test_SCRIPTS_ =                   \
        test_communicator_local_fail.sh

# Build programs associated with test scripts:
check_PROGRAMS +=                      \
        test_communicator_local_fail.x \
        test_def_comps.x               \
        test_def_datetime.x            \
        test_def_elements.x            \
        test_def_grid.x                \
        test_def_points.x              \
        test_init_final.x              \
        test_version.x

if TEST_XML
check_PROGRAMS +=         \
        test_config_xml.x
endif

if TEST_NETCDF
check_PROGRAMS +=                        \
        test_field_interpolation.x       \
        test_interpolation_method_file.x \
        test_read_fesom.x                \
        test_read_icon.x                 \
        test_read_mpiom.x                \
        test_sphere_part.x
endif

if TEST_MPI
check_PROGRAMS +=                                         \
        test_communicator_mpi.x                           \
        test_field_interpolation_parallel1.x              \
        test_field_interpolation_parallel2.x              \
        test_field_interpolation_parallel3.x              \
        test_field_interpolation_parallel4.x              \
        test_global_search_parallel1.x                    \
        test_global_search_parallel2.x                    \
        test_global_search_parallel3.x                    \
        test_interpolation_method_conserv_parallel.x      \
        test_interpolation_method_nnn_parallel.x          \
        test_interpolation_method_parallel.x              \
        test_interpolation_method_patch_parallel.x        \
        test_interpolation_method_patch_smooth_parallel.x \
        test_interpolation_method_spmap_parallel.x        \
        test_nnn_search_parallel1.x                       \
        test_nnn_search_parallel2.x

if TEST_XML
check_PROGRAMS +=                      \
        test_couple_config_parallel1.x \
        test_couple_config_parallel2.x \
        test_couple_config_parallel3.x \
        test_dummy_coupling.x          \
        test_dummy_coupling_c.x
endif

if TEST_NETCDF
check_PROGRAMS +=                            \
        test_field_interpolation_parallel5.x \
        test_field_interpolation_parallel6.x \
        test_field_interpolation_parallel7.x \
        test_read_icon_parallel.x            \
        test_dist_grid_pair_parallel.x       \
        test_interp_grid_parallel.x          \
        test_interp_method_parallel.x        \
        test_interp_method_avg_parallel.x    \
        test_interp_method_nnn_parallel.x    \
        test_interp_method_nnn_parallel2.x   \
        test_interp_weights_parallel.x
endif
endif

TESTS =                         \
        $(test_PROGRAMS_)       \
        $(test_SCRIPTS_)        \
        $(xfail_test_PROGRAMS_) \
        $(xfail_test_SCRIPTS_)

XFAIL_TESTS =                   \
        $(xfail_test_PROGRAMS_) \
        $(xfail_test_SCRIPTS_)

AM_CFLAGS = -I$(top_srcdir)/src -I$(top_srcdir)/contrib \
	$(MPI_CFLAGS) \
	$(YAXT_CFLAGS) \
	$(XML2_CFLAGS) \
	$(MPI_CFLAGS) \
	$(NETCDF_CFLAGS) \
	$(MTIME_CFLAGS)
AM_FCFLAGS = $(FCMODINC)$(top_builddir)/src $(FCPPINC)$(top_builddir)/src $(MPI_FCFLAGS)

LDADD_COMMON = $(top_builddir)/src/libyac.a \
	$(LAPACK_CLIBS) \
	$(MTIME_CLIBS) \
	$(XML2_CLIBS) \
	$(NETCDF_CLIBS) \
	$(YAXT_CLIBS)
LDADD = $(LDADD_COMMON) $(MPI_CLIBS)
FCLDADD = $(LDADD_COMMON) $(MPI_FCLIBS)

if FCMODUC

utest_mod = UTEST.$(FCMODEXT)
else
utest_mod = utest.$(FCMODEXT)
endif

$(utest_mod): utest.$(OBJEXT)
	@if test ! -f $@; then rm -f $<; $(MAKE) $<; fi

test_def_comps.$(OBJEXT)      \
test_def_datetime.$(OBJEXT)   \
test_def_elements.$(OBJEXT)   \
test_def_grid.$(OBJEXT)       \
test_def_points.$(OBJEXT)     \
test_dummy_coupling.$(OBJEXT) \
test_init_final.$(OBJEXT)     \
test_version.$(OBJEXT) : $(utest_mod) test_macros.inc

test_angle_x_SOURCES = test_angle.c tests.c

test_area_x_SOURCES = test_area.c tests.c test_common.c test_common.h

test_bisection_x_SOURCES = test_bisection.c tests.c

test_cell_bnd_circle_x_SOURCES = test_cell_bnd_circle.c tests.c test_common.c test_common.h

test_cell_search_x_SOURCES = test_cell_search.c tests.c test_common.c test_common.h

test_check_overlap_x_SOURCES = test_check_overlap.c tests.c test_common.c test_common.h

test_clipping_x_SOURCES = test_clipping.c tests.c test_common.c test_common.h

test_communicator_local_fail_x_SOURCES = test_communicator_local_fail.c tests.c

test_communicator_local_x_SOURCES = test_communicator_local.c tests.c

test_communicator_mpi_x_SOURCES = test_communicator_mpi.c tests.c

test_compute_overlap_area_x_SOURCES = test_compute_overlap_area.c tests.c test_common.c test_common.h

test_config_xml_x_SOURCES = test_config_xml.c tests.c

test_couple_config_parallel1_x_SOURCES = test_couple_config_parallel1.c tests.c

test_couple_config_parallel2_x_SOURCES = test_couple_config_parallel2.c tests.c test_couple_config_xml_string.h

test_couple_config_parallel3_x_SOURCES = test_couple_config_parallel3.c tests.c test_couple_config_3_xml_string.h

test_def_comps_x_LDADD = $(FCLDADD)
test_def_comps_x_SOURCES = test_def_comps.f90 utest.f90 test_macros.inc

test_def_datetime_x_LDADD = $(FCLDADD)
test_def_datetime_x_SOURCES = test_def_datetime.f90 utest.f90 test_macros.inc

test_def_elements_x_LDADD = $(FCLDADD)
test_def_elements_x_SOURCES = test_def_elements.f90 utest.f90 test_macros.inc

test_def_grid_x_LDADD = $(FCLDADD)
test_def_grid_x_SOURCES = test_def_grid.f90 utest.f90 test_macros.inc

test_def_points_x_LDADD = $(FCLDADD)
test_def_points_x_SOURCES = test_def_points.f90 utest.f90 test_macros.inc

test_dep_list_x_SOURCES = test_dep_list.c tests.c test_common.c test_common.h

test_domain_x_SOURCES = test_domain.c tests.c

test_dummy_coupling_c_x_SOURCES = test_dummy_coupling_c.c tests.c test_common.c test_common.h

test_dummy_coupling_x_LDADD = $(FCLDADD)
test_dummy_coupling_x_SOURCES = test_dummy_coupling.f90 utest.f90 test_macros.inc

test_events_x_SOURCES = test_events.c tests.c tests.h

test_field_interpolation_parallel1_x_SOURCES = test_field_interpolation_parallel1.c tests.c test_common.c test_common.h

test_field_interpolation_parallel2_x_SOURCES = test_field_interpolation_parallel2.c tests.c test_common.c test_common.h

test_field_interpolation_parallel3_x_SOURCES = test_field_interpolation_parallel3.c tests.c test_common.c test_common.h

test_field_interpolation_parallel4_x_SOURCES = test_field_interpolation_parallel4.c tests.c

test_field_interpolation_parallel5_x_SOURCES = test_field_interpolation_parallel5.c weight_file_common.c weight_file_common.h tests.c

test_field_interpolation_parallel6_x_SOURCES = test_field_interpolation_parallel6.c weight_file_common.c weight_file_common.h tests.c

test_field_interpolation_parallel7_x_SOURCES = test_field_interpolation_parallel7.c tests.c test_common.c test_common.h

test_field_interpolation_x_SOURCES = test_field_interpolation.c weight_file_common.c weight_file_common.h tests.c test_common.c test_common.h

test_find_overlap_x_SOURCES = test_find_overlap.c tests.c test_common.c test_common.h

test_gcxgc_x_SOURCES = test_gcxgc.c test_cxc.c tests.c test_cxc.h

test_gcxlatc_x_SOURCES = test_gcxlatc.c test_cxc.c tests.c test_cxc.h

test_generate_cubed_sphere_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)
test_generate_cubed_sphere_x_SOURCES = test_generate_cubed_sphere.c tests.c

test_geometry_x_SOURCES = test_geometry.c tests.c

test_global_search_parallel1_x_SOURCES = test_global_search_parallel1.c tests.c

test_global_search_parallel2_x_SOURCES = test_global_search_parallel2.c tests.c

test_global_search_parallel3_x_SOURCES = test_global_search_parallel3.c tests.c

test_global_search_x_SOURCES = test_global_search.c tests.c

test_grid_bnd_circle_x_SOURCES = test_grid_bnd_circle.c tests.c test_common.c test_common.h

test_grid_x_SOURCES = test_grid.c tests.c test_common.c test_common.h

test_init_final_x_LDADD = $(FCLDADD)
test_init_final_x_SOURCES = test_init_final.f90 utest.f90 test_macros.inc

test_interpolation_method_avg_x_SOURCES = test_interpolation_method_avg.c tests.c test_interpolation_method_common.c test_common.c test_common.h test_interpolation_method_common.h

test_interpolation_method_check_x_SOURCES = test_interpolation_method_check.c tests.c test_interpolation_method_common.c test_common.c test_common.h test_interpolation_method_common.h

test_interpolation_method_conserv_parallel_x_SOURCES = test_interpolation_method_conserv_parallel.c tests.c test_interpolation_method_common.c test_interpolation_method_common.h

test_interpolation_method_conserv_x_SOURCES = test_interpolation_method_conserv.c tests.c test_interpolation_method_common.c test_interpolation_method_common.h

test_interpolation_method_file_x_SOURCES = test_interpolation_method_file.c weight_file_common.c weight_file_common.h tests.c test_interpolation_method_common.c test_common.c test_common.h test_interpolation_method_common.h

test_interpolation_method_hcsbb_x_SOURCES = test_interpolation_method_hcsbb.c tests.c test_common.c test_interpolation_method_common.c test_common.h test_interpolation_method_common.h

test_interpolation_method_nnn_parallel_x_SOURCES = test_interpolation_method_nnn_parallel.c tests.c test_interpolation_method_common.c test_interpolation_method_common.h

test_interpolation_method_nnn_x_SOURCES = test_interpolation_method_nnn.c tests.c test_interpolation_method_common.c test_common.c test_common.h test_interpolation_method_common.h

test_interpolation_method_parallel_x_SOURCES = test_interpolation_method_parallel.c tests.c test_interpolation_method_common.c test_common.c test_common.h test_interpolation_method_common.h

test_interpolation_method_patch_parallel_x_SOURCES = test_interpolation_method_patch_parallel.c tests.c test_interpolation_method_common.c test_interpolation_method_common.h

test_interpolation_method_patch_smooth_parallel_x_SOURCES = test_interpolation_method_patch_smooth_parallel.c tests.c test_interpolation_method_common.c test_interpolation_method_common.h

test_interpolation_method_patch_smooth_x_SOURCES = test_interpolation_method_patch_smooth.c tests.c test_interpolation_method_common.c test_interpolation_method_common.h

test_interpolation_method_patch_x_SOURCES = test_interpolation_method_patch.c tests.c test_interpolation_method_common.c test_interpolation_method_common.h

test_interpolation_method_spmap_parallel_x_SOURCES = test_interpolation_method_spmap_parallel.c tests.c test_interpolation_method_common.c test_common.c test_common.h test_interpolation_method_common.h

test_interpolation_method_spmap_x_SOURCES = test_interpolation_method_spmap.c tests.c test_interpolation_method_common.c test_interpolation_method_common.h

test_interpolation_method_x_SOURCES = test_interpolation_method.c tests.c test_interpolation_method_common.c test_common.c test_common.h test_interpolation_method_common.h

test_interpolation_plan_x_SOURCES = test_interpolation_plan.c tests.c test_common.c test_common.h

test_interval_tree_x_SOURCES = test_interval_tree.c tests.c

test_latcxlatc_x_SOURCES = test_latcxlatc.c test_cxc.c tests.c test_cxc.h

test_loncxlatc_x_SOURCES = test_loncxlatc.c test_cxc.c tests.c test_cxc.h

test_loncxlonc_x_SOURCES = test_loncxlonc.c test_cxc.c tests.c test_cxc.h

test_mask_x_SOURCES = test_mask.c tests.c

test_mergesort_x_SOURCES = test_mergesort.c tests.c

test_nnn_search_parallel1_x_SOURCES = test_nnn_search_parallel1.c tests.c test_common.c test_common.h

test_nnn_search_parallel2_x_SOURCES = test_nnn_search_parallel2.c tests.c test_common.c test_common.h

test_partial_areas_x_SOURCES = test_partial_areas.c tests.c test_common.c test_common.h

test_patch_recovery_x_SOURCES = test_patch_recovery.c tests.c

test_point_in_cell_x_SOURCES = test_point_in_cell.c tests.c test_common.c test_common.h

test_point_search_x_SOURCES = test_point_search.c tests.c test_common.c test_common.h

test_point_sphere_part_x_SOURCES = test_point_sphere_part.c tests.c test_common.c test_common.h

test_points_x_SOURCES = test_points.c tests.c test_common.c test_common.h

test_polecover_x_SOURCES = test_polecover.c tests.c

test_quicksort_x_SOURCES = test_quicksort.c tests.c

test_read_cube_csv_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)
test_read_cube_csv_x_SOURCES = test_read_cube_csv.c tests.c

test_read_fesom_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)
test_read_fesom_x_SOURCES = test_read_fesom.c tests.c

test_read_icon_parallel_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)
test_read_icon_parallel_x_SOURCES = test_read_icon_parallel.c tests.c test_common.c test_common.h

test_read_icon_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)
test_read_icon_x_SOURCES = test_read_icon.c tests.c test_common.c test_common.h

test_read_mpiom_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)
test_read_mpiom_x_SOURCES = test_read_mpiom.c tests.c test_common.c test_common.h

test_sphere_part_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)
test_sphere_part_x_SOURCES = test_sphere_part.c tests.c test_common.c test_common.h

test_dist_grid_utils_x_SOURCES = test_dist_grid_utils.c tests.c

test_dist_grid_pair_parallel_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)
test_dist_grid_pair_parallel_x_SOURCES = test_dist_grid_pair_parallel.c tests.c test_common.c test_common.h

test_interp_grid_parallel_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)
test_interp_grid_parallel_x_SOURCES = test_interp_grid_parallel.c tests.c test_common.c test_common.h

test_interp_method_parallel_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)
test_interp_method_parallel_x_SOURCES = test_interp_method_parallel.c tests.c test_common.c test_common.h

test_interp_method_avg_parallel_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)
test_interp_method_avg_parallel_x_SOURCES = test_interp_method_avg_parallel.c tests.c test_common.c test_common.h

test_interp_method_nnn_parallel_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)
test_interp_method_nnn_parallel_x_SOURCES = test_interp_method_nnn_parallel.c tests.c test_common.c test_common.h

test_interp_method_nnn_parallel2_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)
test_interp_method_nnn_parallel2_x_SOURCES = test_interp_method_nnn_parallel2.c tests.c test_common.c test_common.h

test_interp_weights_parallel_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)
test_interp_weights_parallel_x_SOURCES = test_interp_weights_parallel.c tests.c test_common.c test_common.h

test_interpolation_x_SOURCES = test_interpolation.c tests.c test_common.c test_common.h

test_version_x_LDADD = $(FCLDADD)
test_version_x_SOURCES = test_version.f90 utest.f90 test_macros.inc

AUTOMAKE_OPTIONS = color-tests serial-tests

clean-local:
	-rm -f i.*.L; rm -rf *.x.dSYM *.vtk *.0 *.i

mostlyclean-local:
	-rm -f *.$(FCMODEXT)
