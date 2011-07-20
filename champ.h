#ifdef __with_MPI
#include "mpi.h"
#endif

/* Stuff for the parallelisation of the coupler
   --------------------------------------------
   - variables
   - interfaces
   - macros
*/

  int MPI_is_initialized;
  int MPI_is_initialized_by_cham;
  int MPI_is_finalized;

#ifdef __with_MPI
  MPI_Comm global_comm;

  int err_len;

  char err_string[MPI_MAX_ERROR_STRING];

/* =======================================================================
   Interfaces
   ======================================================================= */

MPI_Comm split ( int global_comp_id );

/* -----------------------------------------------------------------------
   - buffered send
   ----------------------------------------------------------------------- */

int cham_bsend ( void *buf, int lenbuf, MPI_Datatype dtype,
                 int dest, int tag, MPI_Comm comm );

/* -----------------------------------------------------------------------
   - routines used by buffered send
   ----------------------------------------------------------------------- */

static   void   error_in_testany (int imin, int ind, int error);
static   int    free_buffers (long long len_bytes, int free_memory);
static   int    release_buffer (int i, long long len_bytes, int *imin,
                                int free_memory);
#endif /* __with_MPI */

/* =======================================================================
   Macros
   ======================================================================= */

#define MAX(a,b) (a) > (b) ? (a) : (b)


#define ASSERT(c) \
if (!(c)) {\
   fprintf(stderr, "### Assertion violation: %s in %s:%d\n",\
           #c, __FILE__, __LINE__);\
   abort ();\
}

#define ASSERT2(c, a, b) \
if (!(c)) {\
   fprintf(stderr, "### Assertion violation: %s (%s = %d, %s = %d) in %s:%d\n", #c, #a, a, #b, b, __FILE__, __LINE__);\
   abort();\
}
