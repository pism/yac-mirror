noinst_PROGRAMS =							\
	use_case.x							\
	use_case2.x							\
	perf_test_cell_search.x						\
	perf_test_bisection.x						\
	test_bsend.x							\
	test_cell_search.x						\
	test_def_elements.x						\
	test_def_grid.x							\
	test_def_points.x						\
	test_dep_list.x							\
	test_events.x							\
	test_find_overlap.x						\
	test_gcxgc.x							\
	test_gcxlatc.x							\
	test_grid.x							\
	test_init_final.x						\
	test_interpolation.x						\
	test_mask.x							\
	test_new_check_overlap.x					\
	test_overlap.x							\
	test_point_in_cell.x						\
	test_point_search.x						\
	test_points.x							\
	test_polecover.x

lib_LIBRARIES = libyac.a

libyac_a_SOURCES = 							\
	avg_interpolation.c						\
	avg_interpolation.h						\
	bisection_search.c						\
	bucket_search.c							\
	cce_interpolation.c						\
	cce_interpolation.h						\
	check_overlap.c							\
	component.c							\
	component.h							\
	event.c								\
	event.h								\
	find_overlapping_cells.c					\
	finterface.F90							\
	grid.c								\
	grid.h								\
	interface.c							\
	interface.h							\
	interpolation.c							\
	interpolation.h							\
	mask.c								\
	mask.h								\
	mo_finterface.F90						\
	new_check_overlap.c						\
	points.c							\
	points.h							\
	utils.c		 						\
	utils.h								\
	wavg_interpolation.c						\
	wavg_interpolation.h						\
	yac_init.c							\
	yac_finalize.c							\
	yac_search.c

LDADD = libyac.a -lm

AM_FCFLAGS = 

if ! use_iso_c_fortran
AM_FCFLAGS += -D__WITHOUT_ISO_C_BINDING
endif

use_case_x_SOURCES = use_case.c

use_case2_x_SOURCES = use_case2.c

test_bsend_x_SOURCES = test_bsend.c

test_interpolation_x_SOURCES = test_interpolation.c

test_point_in_cell_x_SOURCES = test_point_in_cell.c

test_gcxlatc_x_SOURCES = test_gcxlatc.c

test_gcxgc_x_SOURCES = test_gcxgc.c

test_mask_x_SOURCES = test_mask.c

test_points_x_SOURCES = test_points.c

test_grid_x_SOURCES = test_grid.c

test_dep_list_x_SOURCES = test_dep_list.c

test_polecover_x_SOURCES = test_polecover.c

test_def_elements_x_SOURCES = test_def_elements.F90

test_def_grid_x_SOURCES = test_def_grid.F90

test_def_points_x_SOURCES = test_def_points.F90

test_init_final_x_SOURCES = test_init_final.F90

test_point_search_x_SOURCES = test_point_search.c

test_cell_search_x_SOURCES = test_cell_search.c

test_new_check_overlap_x_SOURCES = test_new_check_overlap.c

test_overlap_x_SOURCES = test_overlap.c

perf_test_cell_search_x_SOURCES = perf_test_cell_search.c

perf_test_bisection_x_SOURCES = perf_test_bisection.c

# dependencies automake does not yet find automatically
finterface.$(OBJEXT): mo_finterface.$(OBJEXT)

ACLOCAL_AMFLAGS=-I m4

TESTS = 								\
	test_bsend.x							\
	test_cell_search.x						\
	test_def_elements.x						\
	test_def_grid.x							\
	test_def_points.x						\
	test_dep_list.x							\
	test_events.x							\
	test_find_overlap.x						\
	test_gcxgc.x							\
	test_gcxlatc.x							\
	test_grid.x							\
	test_init_final.x						\
	test_interpolation.x						\
	test_mask.x							\
	test_new_check_overlap.x					\
	test_overlap.x							\
	test_point_in_cell.x						\
	test_point_search.x						\
	test_points.x							\
	test_polecover.x
