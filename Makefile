.SUFFIXES: .o .f90
#
F90 = ifort
LD  = ifort
F90FLAGS = -pg
LDFLAGS = -pg
#
#-------------------------------------------------------------------------------
# Rules for compilation
#-------------------------------------------------------------------------------
#
default: all
all: test_quicksort test_bisect test_overlap
#
test_quicksort: test_quicksort.o
test_bisection: test_bisection.o
test_overlap:   test_overlap.o
#
test_quicksort.o: test_quicksort.f90 quicksort.o quicksort_index.o
	$(F90) $(F90FLAGS) -c test_quicksort.f90 
#
test_bisection.o: test_bisection.f90 bisection_search.f90
	$(F90) $(F90FLAGS) -c test_bisection.f90
#
quicksort.o: quicksort.f90
	$(F90) $(F90FLAGS) -c quicksort.f90
#
quicksort_index.o: quicksort_index.f90
	$(F90) $(F90FLAGS) -c quicksort_index.f90
#
bisection_search..o: bisection_search.f90
	$(F90) $(F90FLAGS) -c bisection_search.f90
#
#-------------------------------------------------------------------------------
# Rules for executables
#-------------------------------------------------------------------------------
#
test_quicksort: test_quicksort.o quicksort.o quicksort_index.o
	$(LD) *.o -o test_quicksort.x
#
test_bisection: test_bisection.o bisection_search..o
	$(LD) *.o -o test_bisection.x
#
#-------------------------------------------------------------------------------
# Clean directory
#-------------------------------------------------------------------------------
#
clean:
	-rm -f *.o *.x *.mod *.MOD
	-rm -f i.*.F90
	-rm -f fort.10 fort.11
