#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#ifdef USE_MPI
#include "mpi.h"
#endif

/* Stuff for the parallelisation of the coupler
   --------------------------------------------
   - variables
   - interfaces
   - macros
*/

  int MPI_is_initialized;
  int MPI_is_initialized_by_yac;
  int MPI_is_finalized;

#ifdef USE_MPI

  MPI_Comm global_comm;

  int global_size;
  int global_rank;

  int err_len;

  char err_string[MPI_MAX_ERROR_STRING];

/* =======================================================================
   Interfaces USE_MPI
   ======================================================================= */

/* -----------------------------------------------------------------------
   - communicator splitting
   ----------------------------------------------------------------------- */

MPI_Comm split ( unsigned int global_comp_id );

/* -----------------------------------------------------------------------
   - buffered send
   ----------------------------------------------------------------------- */

/** \example test_bsend.c
 *
 * These are some examples on how to use \ref yac_bsend.
 */

int yac_bsend ( void *buf, int lenbuf, MPI_Datatype dtype,
                int dest, int tag, MPI_Comm comm );

#else

/* =======================================================================
   Interfaces __without_MPI
   ======================================================================= */

int split ( unsigned int global_comp_id );

#endif /* USE_MPI */

/* =======================================================================
   Macros
   ======================================================================= */

#define MAX(a,b) ((a) > (b) ? (a) : (b))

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
