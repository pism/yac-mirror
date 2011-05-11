.SUFFIXES: .o .f90
#
CC      = gcc -pg
CFLAGS  = -Wall -std=c99 -pg -Df2cFortran

FC = gfortran
LD  = gfortran
FFLAGS = -pg
LDFLAGS =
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
# Objects
UTILS_OBJ       = utils.o

BITEST_OBJ      = bisection_search.o test_bisection.o
BIPERFTEST_OBJ  = bisection_search.o test_perf_bisection.o
OVTEST_OBJ      = check_overlap.o test_overlap.o
BSTEST_OBJ      = bucket_search.o cell_covers_pole.o bisection_search.o \
                  grid.o utils.o test_bucket_search.o
DEFGRIDTEST_OBJ = interface.o def_grid.o test_def_grid.o
DEFELEMTEST_OBJ = interface.o mo_interface.o def_elements.o test_def_elements.o
DEFPOINTEST_OBJ = interface.o mo_interface.o def_points.o test_def_points.o
PCTEST_OBJ      = cell_covers_pole.o test_polecover.o
FOCTEST_OBJ     = find_overlapping_cells.o utils.o grid.o check_overlap.o \
                  test_find_overlap.o
PCTEST_OBJ      = cell_covers_pole.o test_polecover.o
DPTEST_OBJ      = utils.o test_dep_list.o
GRTEST_OBJ      = grid.o utils.o test_grid.o
# general rules

-include $(SRCS:%.c=%.P)

%.o: %.c
	$(CC) $(CFLAGS) -MD -c $< -o $@
	@cp -f $*.d $*.P; \
      sed -e 's/#.*//' -e 's/^[^:]*: *//' -e 's/ *\\$$//' \
          -e '/^$$/ d' -e 's/$$/ :/' < $*.d >> $*.P; \
	rm -f $*.d

# targets

all: $(TESTS)

test_bisection.x: $(BITEST_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

test_perf_bisection.x: $(BIPERFTEST_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

test_overlap.x: $(OVTEST_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

test_bucket_search.x: $(BSTEST_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

test_def_grid.x: $(DEFGRIDTEST_OBJ)
	$(FC) $(FFLAGS) $^ -o $@ $(LDFLAGS)

test_def_elements.x: $(DEFELEMTEST_OBJ)
	$(FC) $(FFLAGS) $^ -o $@ $(LDFLAGS)

test_def_points.x: $(DEFPOINTEST_OBJ)
	$(FC) $(FFLAGS) $^ -o $@ $(LDFLAGS)

test_polecover.x: $(PCTEST_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

test_find_overlap.x: $(FOCTEST_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

test_dep_list.x: $(DPTEST_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

# dependencies

test_bisection.o test_perf_bisection.o test_overlap.o test_bucket_search.o \
test_polecover.o bucket_search.o check_overlap.o find_overlapping_cells.o  \
test_find_overlap.o : $(COUPHAM_HEADER)

utils.h : utils.o

test_grid.x: $(GRTEST_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)
#
#-------------------------------------------------------------------------------
# Fortran API Test programms
#-------------------------------------------------------------------------------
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
#                     User API
#-------------------------------------------------------------------------------
# Fortran Subroutines
#-------------------------------------------------------------------------------
#
def_grid.o: def_grid.f90 mo_interface.o
	$(FC) $(FFLAGS) -c def_grid.f90
#
def_elements.o: def_elements.f90 mo_interface.o
	$(FC) $(FFLAGS) -c def_elements.f90
#
def_points.o: def_points.f90 mo_interface.o
	$(FC) $(FFLAGS) -c def_points.f90
#
mo_interface.o: mo_interface.f90
	$(FC) $(FFLAGS) -c mo_interface.f90
#
#-------------------------------------------------------------------------------
# C/Fortran User Interface
#-------------------------------------------------------------------------------
#
interface.o: interface.c interface.h cfortran.h
	$(CC) $(CFLAGS) -c interface.c
#
#-------------------------------------------------------------------------------
# Clean directory
#-------------------------------------------------------------------------------
#
clean:
	-rm -f *.o *.x *.mod *.MOD *.P
	-rm -f gmon.out
