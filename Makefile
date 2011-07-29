.SUFFIXES: .o .f90
#
CC      = gcc
CFLAGS  = -Wall -std=c99 -pg -D__WITHOUT_ISO_C_BINDING -Df2cFortran
#CFLAGS  = -Wall -std=c99 -pg

FC      = gfortran
FFLAGS  = -pg -D__WITHOUT_ISO_C_BINDING

LD      = gfortran -pg
LDFLAGS = -lm
#
#-------------------------------------------------------------------------------
# Rules
#-------------------------------------------------------------------------------
#
default: all
#
SRCS = $(shell find -name "*.c")
TESTS = $(patsubst %.c,%.x,$(shell ls test_*.c 2> /dev/null))
TESTS += $(patsubst %.f90,%.x,$(shell ls test_*.f90 2> /dev/null))
TESTS += $(patsubst %.F90,%.x,$(shell ls test_*.F90 2> /dev/null))

PERF = $(patsubst %.c,%.x,$(shell ls perf_*.c 2> /dev/null))
PERF += $(patsubst %.f90,%.x,$(shell ls perf_*.f90 2> /dev/null))
PERF += $(patsubst %.F90,%.x,$(shell ls perf_*.F90 2> /dev/null))
# Objects
UTILS_OBJ       = utils.o

BITEST_OBJ      = bisection_search.o test_bisection.o
BIPERFTEST_OBJ  = bisection_search.o perf_test_bisection.o
OVTEST_OBJ      = check_overlap.o test_overlap.o
NOVTEST_OBJ     = new_check_overlap.o check_overlap.o test_new_check_overlap.o
CSTEST_OBJ      = bucket_search.o bisection_search.o grid.o utils.o \
                  find_overlapping_cells.o check_overlap.o test_cell_search.o
PSTEST_OBJ      = bucket_search.o bisection_search.o grid.o utils.o \
                  find_overlapping_cells.o check_overlap.o test_point_search.o
CSPERFTEST_OBJ  = bucket_search.o bisection_search.o grid.o utils.o \
                  find_overlapping_cells.o check_overlap.o perf_test_cell_search.o
INITFINTEST_OBJ = interface.o finterface.o mo_finterface.o test_init_final.o utils.o grid.o \
                  component.o points.o yac_init.o yac_finalize.o yac_search.o
DEFGRIDTEST_OBJ = interface.o finterface.o mo_finterface.o test_def_grid.o utils.o grid.o\
                  component.o points.o yac_init.o yac_finalize.o  yac_search.o 
DEFELEMTEST_OBJ = interface.o finterface.o mo_finterface.o test_def_elements.o utils.o \
                  grid.o component.o points.o yac_init.o yac_finalize.o  yac_search.o 
DEFPOINTEST_OBJ = interface.o finterface.o mo_finterface.o test_def_points.o utils.o grid.o \
                  component.o points.o yac_init.o yac_finalize.o  yac_search.o 
PCTEST_OBJ      = grid.o utils.o test_polecover.o
FOCTEST_OBJ     = find_overlapping_cells.o utils.o grid.o check_overlap.o \
                  test_find_overlap.o
EVTEST_OBJ      = event.o utils.o test_events.o
DPTEST_OBJ      = utils.o test_dep_list.o
GRTEST_OBJ      = grid.o utils.o test_grid.o
POTEST_OBJ      = grid.o utils.o points.o test_points.o
MATEST_OBJ      = utils.o grid.o points.o mask.o interpolation.o avg_interpolation.o \
                  wavg_interpolation.o cce_interpolation.o bucket_search.o \
                  bisection_search.o find_overlapping_cells.o check_overlap.o \
                  test_mask.o
GXGTEST_OBJ     = new_check_overlap.o test_gcxgc.o
GXLTEST_OBJ     = new_check_overlap.o test_gcxlatc.o
PICTEST_OBJ     = check_overlap.o test_point_in_cell.o
INTTEST_OBJ     = grid.o utils.o interpolation.o avg_interpolation.o bucket_search.o \
                  bisection_search.o grid.o utils.o find_overlapping_cells.o \
                  check_overlap.o wavg_interpolation.o cce_interpolation.o points.o \
                  test_interpolation.o
BSEND_OBJ       = yac_send.o test_bsend.o 
USE_CASE_OBJ    = utils.o grid.o points.o mask.o interpolation.o avg_interpolation.o \
                  wavg_interpolation.o cce_interpolation.o bucket_search.o \
                  bisection_search.o find_overlapping_cells.o check_overlap.o \
                  use_case.o
USE_CASE2_OBJ   = utils.o grid.o points.o mask.o interpolation.o avg_interpolation.o \
                  wavg_interpolation.o cce_interpolation.o bucket_search.o \
                  bisection_search.o find_overlapping_cells.o check_overlap.o \
                  use_case2.o
# general rules

-include $(SRCS:%.c=%.P)

%.o: %.c
	$(CC) $(CFLAGS) -MD -c $< -o $@
	@cp -f $*.d $*.P; \
      sed -e 's/#.*//' -e 's/^[^:]*: *//' -e 's/ *\\$$//' \
          -e '/^$$/ d' -e 's/$$/ :/' < $*.d >> $*.P; \
	rm -f $*.d

# targets

all: $(TESTS) $(PERF) use_case.x use_case2.x

tests:
	make all
	rm -f tests.log
	find . -name "test_*.x" -exec bash -c "(echo \"running test {}\" && \
                                          echo \"running test {}\" >> tests.log && {} >> tests.log) && \
                                          echo -e \"  \E[34mOK\033[0m\" || \
                                          echo -e \"  \E[31m\033[1mERROR\033[0m\"" \;

use_case.x: $(USE_CASE_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

use_case2.x: $(USE_CASE2_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

test_bisection.x: $(BITEST_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

perf_test_bisection.x: $(BIPERFTEST_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

test_overlap.x: $(OVTEST_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

test_new_check_overlap.x: $(NOVTEST_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

test_cell_search.x: $(CSTEST_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

test_point_search.x: $(PSTEST_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

perf_test_cell_search.x: $(CSPERFTEST_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

test_def_grid.x: $(DEFGRIDTEST_OBJ)
	$(FC) $(FFLAGS) $^ -o $@ $(LDFLAGS)

test_def_elements.x: $(DEFELEMTEST_OBJ)
	$(FC) $(FFLAGS) $^ -o $@ $(LDFLAGS)

test_def_points.x: $(DEFPOINTEST_OBJ)
	$(FC) $(FFLAGS) $^ -o $@ $(LDFLAGS)

test_init_final.x: $(INITFINTEST_OBJ)
	$(FC) $(FFLAGS) $^ -o $@ $(LDFLAGS)

test_polecover.x: $(PCTEST_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

test_find_overlap.x: $(FOCTEST_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

test_dep_list.x: $(DPTEST_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

test_grid.x: $(GRTEST_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

test_points.x: $(POTEST_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

test_mask.x: $(MATEST_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

test_gcxgc.x: $(GXGTEST_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

test_gcxlatc.x: $(GXLTEST_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

test_point_in_cell.x: $(PICTEST_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

test_interpolation.x: $(INTTEST_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

test_events.x: $(EVTEST_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

test_bsend.x: $(BSEND_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)
#
#-------------------------------------------------------------------------------
# Fortran API Test programms
#-------------------------------------------------------------------------------
#
test_init_final.o: test_init_final.F90
	$(FC) $(FFLAGS) -c test_init_final.F90
#
test_def_elements.o: test_def_elements.F90
	$(FC) $(FFLAGS) -c test_def_elements.F90
# 
test_def_points.o: test_def_points.F90
	$(FC) $(FFLAGS) -c test_def_points.F90
# 
test_def_grid.o: test_def_grid.F90
	$(FC) $(FFLAGS) -c test_def_grid.F90
# 
#-------------------------------------------------------------------------------
# Fortran User API
#-------------------------------------------------------------------------------
#
finterface.o: finterface.F90 mo_finterface.o
	$(FC) $(FFLAGS) -c finterface.F90
#
mo_finterface.o: mo_finterface.F90
	$(FC) $(FFLAGS) -c mo_finterface.F90
#
#-------------------------------------------------------------------------------
# C User API and internal C interfaces
#-------------------------------------------------------------------------------
#
interface.o: interface.c interface.h cfortran.h grid.c utils.c yac_init.o yac_finalize.o yac_search.o
	$(CC) $(CFLAGS) -c interface.c
yac_finalize.o: yac_finalize.c
	$(CC) $(CFLAGS) -c yac_finalize.c
yac_init.o: yac_init.c
	$(CC) $(CFLAGS) -c yac_init.c
yac_search.o: yac_search.c
	$(CC) $(CFLAGS) -c yac_search.c
#
#-------------------------------------------------------------------------------
# Clean directory
#-------------------------------------------------------------------------------
#
clean:
	-rm -f *.o *.x *.mod *.MOD *.P
	-rm -f gmon.out
