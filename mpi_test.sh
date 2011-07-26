CPPKEY="-D__with_MPI -D__WITHOUT_ISO_C_BINDING -Df2cFortran"
CPPKEY="-D__with_MPI"

CC="/home/rene/OpenMPI-1.4.3_G95/bin/mpicc"
CFLAGS="-c -g -Wall -std=c99 -pg -Df2cFortran"

FC="/home/rene/OpenMPI-1.4.3_G95/bin/mpif90"
FFLAGS="-c -g -pg"

LD="/home/rene//OpenMPI-1.4.3_G95/bin/mpif90"
LDFLAGS="-pg -lm"

echo $CPPKEY

$CC $CFLAGS $CPPKEY cham_init.c
$CC $CFLAGS $CPPKEY cham_finalize.c
$CC $CFLAGS $CPPKEY cham_send.c
$CC $CFLAGS $CPPKEY mpi_test1.c
$CC cham_init.o cham_finalize.o cham_send.o mpi_test1.o -o mpi_test1

$CC $CFLAGS $CPPKEY component.c
$CC $CFLAGS $CPPKEY grid.c
$CC $CFLAGS $CPPKEY mask.c
$CC $CFLAGS $CPPKEY points.c
$CC $CFLAGS $CPPKEY utils.c
$CC $CFLAGS $CPPKEY split.c
$CC $CFLAGS $CPPKEY avg_interpolation.c
$CC $CFLAGS $CPPKEY wavg_interpolation.c
$CC $CFLAGS $CPPKEY cce_interpolation.c
$CC $CFLAGS $CPPKEY interpolation.c
$CC $CFLAGS $CPPKEY interface.c
$CC $CFLAGS $CPPKEY cham_search.c

$FC $FFLAGS $CPPKEY mo_finterface.F90
$FC $FFLAGS $CPPKEY finterface.F90
$FC $FFLAGS $CPPKEY test_init_final.F90

$LD $LDFLAGS cham_init.o cham_search.o cham_finalize.o split.o component.o grid.o mask.o points.o avg_interpolation.o wavg_interpolation.o cce_interpolation.o interpolation.o utils.o mo_finterface.o interface.o finterface.o test_init_final.o -o test_init_final
