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

# Header
COUPHAM_HEADER  = utils.h coupham.h

# Objects
UTILS_OBJ       = utils.o

BITEST_OBJ      = bisection_search.o test_bisection.o
BIPERFTEST_OBJ  = bisection_search.o test_perf_bisection.o
OVTEST_OBJ      = check_overlap.o test_overlap.o
BSTEST_OBJ      = bucket_search.o cell_covers_pole.o bisection_search.o \
                  utils.o test_bucket_search.o
DEFGRIDTEST_OBJ = def_grid.o test_def_grid.o
DEFELEMTEST_OBJ = def_elements_.o mo_interfaces.o def_elements.o test_def_elements.o
DEFPOINTEST_OBJ = def_points_.o mo_interfaces.o def_points.o test_def_points.o
PCTEST_OBJ      = cell_covers_pole.o test_polecover.o
FOCTEST_OBJ     = find_overlapping_cells.o utils.o check_overlap.o test_find_overlap.o
ROUTINES_OBJ    = def_point_mask.o def_cell_mask.o def_point_connectivity.o
DPTEST_OBJ      = utils.o test_dep_list.o
# general rules

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# targets

all: test_bisection.x test_overlap.x test_perf_bisection.x \
     test_bucket_search.x test_polecover.x test_def_grid.x \
     test_def_elements.x test_find_overlap.x test_def_points.x \
     test_dep_list.x ROUTINES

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

ROUTINES: $(ROUTINES_OBJ)

# dependencies

test_bisection.o test_perf_bisection.o test_overlap.o test_bucket_search.o \
test_polecover.o bucket_search.o check_overlap.o find_overlapping_cells.o  \
test_find_overlap.o : $(COUPHAM_HEADER)

utils.h : utils.o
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
def_elements.o: def_elements.f90 mo_interfaces.o
	$(FC) $(FFLAGS) -c def_elements.f90
#
def_points.o: def_points.f90 mo_interfaces.o
	$(FC) $(FFLAGS) -c def_points.f90
#
mo_interfaces.o: mo_interfaces.f90
	$(FC) $(FFLAGS) -c mo_interfaces.f90
#
#-------------------------------------------------------------------------------
# C Subroutines
#-------------------------------------------------------------------------------
#
def_grid.o: def_grid.c cfortran.h
	$(CC) $(CFLAGS) -c def_grid.c
#
def_elements_.o: def_elements_.c cfortran.h
	$(CC) $(CFLAGS) -c def_elements_.c
#
def_points_.o: def_points_.c cfortran.h
	$(CC) $(CFLAGS) -c def_points_.c
#
#-------------------------------------------------------------------------------
# Clean directory
#-------------------------------------------------------------------------------
#
clean:
	-rm -f *.o *.x *.mod *.MOD
	-rm -f gmon.out
