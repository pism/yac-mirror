#include <string.h>
#include <stdlib.h>
#include "champ.h"

MPI_Comm split ( int global_comp_id ) {

  int ierr;
  int myid;
  int key;
  int color;

#ifdef __with_MPI

  MPI_Comm comm;
  MPI_Comm newcomm;

  comm  = global_comm;
  color = global_comp_id;
  key   = 0;
 
  MPI_Comm_rank (comm, &myid);

  ierr = MPI_Comm_split(comm, color, key, &newcomm);

#else

    

#endif


  return newcomm;
}
