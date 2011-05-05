.SUFFIXES: .o .f90
#
CC      = gcc -pg
CFLAGS  = -Wall -pg -Df2cFortran

F90 = gfortran
LD  = gfortran
F90FLAGS = -pg
LDFLAGS = -pg
#
#-------------------------------------------------------------------------------
# Rules
#-------------------------------------------------------------------------------
#
default:
#
test_quicksort: test_quicksort.o
test_bisection: test_bisection.o
test_perf_bisection: test_perf_bisection.o
test_overlap:   test_overlap.o
test_transrot:  test_transrot.o
#
#-------------------------------------------------------------------------------
# C rules
#-------------------------------------------------------------------------------
#

# Objects
BITEST_OBJ  = bisection_search_c.o test_bisection_c.o
BIPERFTEST_OBJ  = bisection_search_c.o test_perf_bisection_c.o
OVTEST_OBJ  = check_overlap_c.o test_overlap_c.o

# general rules

%_c.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# targets

all: test_bisection_c.x test_overlap_c.x

test_bisection_c.x: $(BITEST_OBJ)
	$(CC) $(CFLAGS) $^ -o $@.x $(LDFLAGS)

test_perf_bisection_c.x: $(BIPERFTEST_OBJ)
	$(CC) $(CFLAGS) $^ -o $@.x $(LDFLAGS)

test_overlap_c.x: $(OVTEST_OBJ)
	$(CC) $(CFLAGS) $^ -o $@.x $(LDFLAGS)

# dependencies

test_bisection_c.o test_perf_bisection_c.o test_overlap_c.o check_overlap_c.o: coupham.h 

#
#-------------------------------------------------------------------------------
# Test programms
#-------------------------------------------------------------------------------
#
test_def_elements.o: test_def_elements.F90
	$(F90) $(F90FLAGS) -c test_def_elements.F90
# 
test_def_grid.o: test_def_grid.F90
	$(F90) $(F90FLAGS) -c test_def_grid.F90
# 
test_quicksort.o: test_quicksort.f90
	$(F90) $(F90FLAGS) -c test_quicksort.f90 
#
test_bisection.o: test_bisection.f90
	$(F90) $(F90FLAGS) -c test_bisection.f90
#
test_perf_bisection.o: test_perf_bisection.f90
	$(F90) $(F90FLAGS) -c test_perf_bisection.f90
#
test_overlap.o: test_overlap.F90 coupham_structs.o test_macros.inc
	$(F90) $(F90FLAGS) -c test_overlap.F90
#
test_transrot.o: test_transrot.F90 coupham_structs.o test_macros.inc
	$(F90) $(F90FLAGS) -c test_transrot.F90
#
test_polecover.o: test_polecover.F90 coupham_structs.o test_macros.inc
	$(F90) $(F90FLAGS) -c test_polecover.F90
#
#-------------------------------------------------------------------------------
# Modules
#-------------------------------------------------------------------------------
#
coupham_structs.o: coupham_structs.f90
	$(F90) $(F90FLAGS) -c coupham_structs.f90
#
#-------------------------------------------------------------------------------
# Fortran Subroutines
#-------------------------------------------------------------------------------
#
quicksort.o: quicksort.f90
	$(F90) $(F90FLAGS) -c quicksort.f90
#
quicksort_index.o: quicksort_index.f90
	$(F90) $(F90FLAGS) -c quicksort_index.f90
#
bisection_search.o: bisection_search.f90
	$(F90) $(F90FLAGS) -c bisection_search.f90
#
check_overlap.o: check_overlap.F90 coupham_structs.o
	$(F90) $(F90FLAGS) -c check_overlap.F90
#
transrot.o: transrot.f90 coupham_structs.o
	$(F90) $(F90FLAGS) -c transrot.f90
#
transrot_back.o: transrot.f90 coupham_structs.o
	$(F90) $(F90FLAGS) -c transrot_back.f90
#
cell_covers_pole.o: cell_covers_pole.f90 coupham_structs.o
	$(F90) $(F90FLAGS) -c cell_covers_pole.f90
#
def_elements.o: def_elements.f90 mo_interfaces.o
	$(F90) $(F90FLAGS) -c def_elements.f90
#
mo_interfaces.o: mo_interfaces.f90
	$(F90) $(F90FLAGS) -c mo_interfaces.f90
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
#-------------------------------------------------------------------------------
# Rules for executables
#-------------------------------------------------------------------------------
#
test_quicksort: test_quicksort.o quicksort.o quicksort_index.o
	$(LD) $(LDFLAGS) *.o -o test_quicksort.x
#
test_bisection: test_bisection.o bisection_search.o
	$(LD) $(LDFLAGS) *.o -o $@.x
#
test_perf_bisection: test_perf_bisection.o bisection_search.o
	$(LD) $(LDFLAGS) *.o -o $@.x
#
test_overlap: test_overlap.o test_macros.inc check_overlap.o
	$(LD) $(LDFLAGS) *.o -o $@.x
#
test_transrot: test_transrot.o test_macros.inc transrot.o transrot_back.o
	$(LD) $(LDFLAGS) *.o -o $@.x
#
test_polecover: test_polecover.o test_macros.inc cell_covers_pole.o coupham_structs.o
	$(LD) $(LDFLAGS) *.o -o $@.x
#
test_def_elements:  coupham_structs.o def_elements_.o def_elements.o test_def_elements.o 
	$(LD) $(LDFLAGS) coupham_structs.o def_elements_.o def_elements.o test_def_elements.o -o $@.x
#
test_def_grid: def_grid.o test_def_grid.o 
	$(LD) $(LDFLAGS) def_grid.o test_def_grid.o -o $@.x
#
#-------------------------------------------------------------------------------
# Clean directory
#-------------------------------------------------------------------------------
#
clean:
	-rm -f *.o *.x *.mod *.MOD
	-rm -f i.*.F90
	-rm -f fort.10 fort.11
	-rm -f gmon.out
