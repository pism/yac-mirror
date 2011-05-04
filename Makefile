.SUFFIXES: .o .f90
#
CC      = gcc -pg
CFLAGS  = -Wall -std=c99 -pg
LDFLAGS = -pg
#
#-------------------------------------------------------------------------------
# Rules
#-------------------------------------------------------------------------------
#
default: all
#

# Objects
BITEST_OBJ  = bisection_search.o test_bisection.o
BIPERFTEST_OBJ  = bisection_search.o test_perf_bisection.o
OVTEST_OBJ  = check_overlap.o test_overlap.o
BSTEST_OBJ = bucket_search.o test_bucket_search.o

# general rules

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# targets

all: test_bisection.x test_overlap.x test_perf_bisection.x test_bucket_search.x

test_bisection.x: $(BITEST_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

test_perf_bisection.x: $(BIPERFTEST_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

test_overlap.x: $(OVTEST_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

test_bucket_search.x: $(BSTEST_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)
# dependencies

test_bisection.o test_perf_bisection.o test_overlap.o test_bucket_search.o bucket_search.o check_overlap.o: coupham.h 

clean:
	-rm -f *.o *.x *.mod *.MOD
	-rm -f gmon.out
