CPPKEY="-D__with_MPI -D__WITHOUT_ISO_C_BINDING -Df2cFortran"
CPPKEY="-D__with_MPI"

CC="/home/rene/OpenMPI-1.4.3_g95/bin/mpicc"
CFLAGS="-c -g -Wall -std=c99 -pg -I../src -Df2cFortran"

FC="/home/rene/OpenMPI-1.4.3_g95/bin/mpif90"
FFLAGS="-c -I../include  -I../src -g -pg"

LD="/home/rene//OpenMPI-1.4.3_g95/bin/mpif90"
LDFLAGS="-pg -lm -I../src"

echo $CPPKEY

cd src

$CC $CFLAGS $CPPKEY yac_init.c
$CC $CFLAGS $CPPKEY yac_finalize.c
$CC $CFLAGS $CPPKEY yac_send.c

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
$CC $CFLAGS $CPPKEY yac_search.c

$FC $FFLAGS $CPPKEY mo_finterface.F90
$FC $FFLAGS $CPPKEY finterface.F90

cd ../tests

$CC $CFLAGS $CPPKEY test_bsend.c

$CC ../src/yac_init.o     \
    ../src/yac_finalize.o \
    ../src/yac_send.o test_bsend.o -o test_bsend.x

$FC $FFLAGS $CPPKEY test_init_final.F90

$LD $LDFLAGS ../src/yac_init.o      \
             ../src/yac_search.o    \
             ../src/yac_finalize.o  \
             ../src/split.o         \
             ../src/component.o     \
             ../src/grid.o          \
             ../src/mask.o          \
             ../src/points.o        \
             ../src/avg_interpolation.o  \
             ../src/wavg_interpolation.o \
             ../src/cce_interpolation.o  \
             ../src/interpolation.o \
             ../src/utils.o         \
             ../src/mo_finterface.o \
             ../src/interface.o     \
             ../src/finterface.o    \
             test_init_final.o -o test_init_final.x
