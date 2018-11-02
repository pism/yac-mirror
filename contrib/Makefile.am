if ENABLE_LIB_ONLY
check_LIBRARIES = libgridio.a
else
noinst_LIBRARIES = libgridio.a
noinst_PROGRAMS = weights2vtk.x
endif

AM_CFLAGS = -I$(srcdir)/../src $(NETCDF_C_INCLUDE) $(MPI_C_INCLUDE)

libgridio_a_SOURCES = read_icon_grid.c read_icon_grid.h	              \
                      read_icon_data.c read_icon_data.h               \
                      read_woa_data.c read_woa_data.h 	              \
                      read_fortran_data.c read_fortran_data.h	      \
                      read_mpiom_grid.c read_mpiom_grid.h	      \
                      read_fesom_grid.c read_fesom_grid.h	      \
                      read_cube_csv_grid.c read_cube_csv_grid.h	      \
                      generate_cubed_sphere.c generate_cubed_sphere.h \
                      generate_reg2d.c generate_reg2d.h               \
                      vtk_output.c vtk_output.h                       \
                      grid2vtk.c grid2vtk.h

weights2vtk_x_SOURCES = weights2vtk.c
weights2vtk_x_LDADD = libgridio.a ../src/libyac.a ../mtime/libmtime.a $(XML2_C_LIB) -lm $(LAPACK_C_LIB) $(NETCDF_C_LIB) $(MPI_C_LIB)
