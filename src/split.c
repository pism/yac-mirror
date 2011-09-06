#include <string.h>
#include <stdlib.h>
#include "yacpar.h"

#ifdef __with_MPI

MPI_Comm split ( unsigned int global_comp_id ) {

  int ierr;
  int myid;
  int key;
  int color;

  MPI_Comm comm;
  MPI_Comm newcomm;

  comm  = global_comm;
  color = global_comp_id;
  key   = 0;

#ifdef DEBUG
  printf ("MPI_Comm_split uses color %d \n", color);
#endif

  MPI_Comm_rank (comm, &myid);

  ierr = MPI_Comm_split(comm, color, key, &newcomm);

#else

int split ( unsigned int global_comp_id ) {

  int newcomm = 0;

#endif

  return newcomm;
}
