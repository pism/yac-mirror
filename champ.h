#include "mpi.h"

/* Stuff for the parallelisation of the coupler
   --------------------------------------------

   - routines
   - macros

/* =======================================================================
   Interfaces
   ======================================================================= */

/* -----------------------------------------------------------------------
   - Initialisation
   ----------------------------------------------------------------------- */

void cham_init ();

int cham_init_comp ( char * comp_name, int comp_id, MPI_comm comp_comm );

/* -----------------------------------------------------------------------
   - Finalisation
   ----------------------------------------------------------------------- */

int cham_finalize ();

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
