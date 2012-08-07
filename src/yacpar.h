#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#ifdef USE_MPI
#include <mpi.h>
#endif

#include "communicator.h"

/* Stuff for the parallelisation of the coupler
   --------------------------------------------
   - variables
   - interfaces
   - macros
*/

  int MPI_is_initialized;
  int MPI_is_initialized_by_yac;
  int MPI_is_finalized;

struct communicator world_comm; //! derived from a copy of MPI_COMM_WORLD in yac_init

#ifdef USE_MPI

  int world_size;
  int world_rank;

  int err_len;

  char err_string[MPI_MAX_ERROR_STRING];

/*  =======================================================================
    Interfaces USE_MPI
    ======================================================================= */

 /* -----------------------------------------------------------------------
    - buffered send
    ----------------------------------------------------------------------- */

 /** \example test_bsend.c
  *
  * These are some examples on how to use \ref yac_bsend.
  */

  int yac_bsend ( void *buf, int lenbuf, MPI_Datatype dtype,
                 int dest, int tag, MPI_Comm comm );
#endif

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
