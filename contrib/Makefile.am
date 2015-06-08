noinst_LIBRARIES = libgridio.a

libgridio_a_SOURCES = read_icon_grid.c read_icon_grid.h	      \
                      read_icon_data.c read_icon_data.h       \
                      read_woa_data.c read_woa_data.h 	      \
                      read_fortran_data.c read_fortran_data.h	\
                      read_mpiom_grid.c read_mpiom_grid.h	    \
                      read_fesom_grid.c read_fesom_grid.h	    \
                      read_cube_csv_grid.c read_cube_csv_grid.h	    \
                      generate_cubed_sphere.c generate_cubed_sphere.h	    \
                      vtk_output.c vtk_output.h

AM_CFLAGS = -I$(srcdir)/../src $(NETCDF_C_INCLUDE)

