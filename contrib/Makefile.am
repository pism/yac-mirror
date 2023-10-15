lib_LIBRARIES = libyac_utils.a

include_HEADERS =               \
        yac_utils.h             \
        generate_cubed_sphere.h \
        generate_reg2d.h        \
        grid2vtk.h              \
        read_cube_csv_grid.h    \
        test_function.h         \
        vtk_output.h            \
        read_grid.h             \
        read_fesom_grid.h       \
        read_icon_grid.h        \
        read_mpiom_grid.h       \
        read_scrip_grid.h       \
        read_woa_data.h         \
        duplicate_stencils.h

libyac_utils_a_SOURCES =        \
        duplicate_stencils.c    \
        duplicate_stencils.h    \
        generate_cubed_sphere.c \
        generate_cubed_sphere.h \
        generate_reg2d.c        \
        generate_reg2d.h        \
        grid2vtk.c              \
        grid2vtk.h              \
        read_cube_csv_grid.c    \
        read_cube_csv_grid.h    \
        test_function.c         \
        test_function.h         \
        vtk_output.c            \
        vtk_output.h

if HAVE_NETCDF
libyac_utils_a_SOURCES +=       \
        read_grid.c             \
        read_grid.h             \
        read_fesom_grid.c       \
        read_fesom_grid.h       \
        read_icon_grid.c        \
        read_icon_grid.h        \
        read_mpiom_grid.c       \
        read_mpiom_grid.h       \
        read_scrip_grid.c       \
        read_scrip_grid.h       \
        read_woa_data.c         \
        read_woa_data.h
endif

AM_CFLAGS = \
	-I$(top_srcdir)/src \
	-I$(top_srcdir)/src/core \
	$(MPI_CFLAGS) \
	$(YAXT_CFLAGS) \
	$(NETCDF_CFLAGS)

clean-local:
	-rm -rf *.x.dSYM
