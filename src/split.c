#include <string.h>
#include <stdlib.h>
#include "yacpar.h"

/** \file split.c
  * \brief Communicator splitting
  *
  * See source code for further comments.
  *
  * Doxygen is only able to diplay the doxygenised comments for one incarnation of split.
  *
 **/

#ifdef USE_MPI


MPI_Comm split ( unsigned int global_comp_id ) {

/* MPI version for communicator splitting

   Wrapper routine for MPI_Comm_split. */

  int ierr;
  int myid;
  int key;
  int color;

  MPI_Comm comm;
  MPI_Comm newcomm;

  ierr = MPI_Comm_dup ( global_comm, &comm );
  color = global_comp_id;
  key   = 0;

#ifdef DEBUG
  printf ("MPI_Comm_split uses color %d \n", color);
#endif

  MPI_Comm_rank (comm, &myid);

  ierr = MPI_Comm_split(comm, color, key, &newcomm);

#else

int split ( unsigned int global_comp_id ) {

/*  non-MPI version for communicator splitting

    The non-MPI variante does not have the communicator concept.
    It is only called for reasons of symmetry to the MPI call stack.
    Thus, nothing is done here. */

  int newcomm = 0;

#endif

  return newcomm;
}
