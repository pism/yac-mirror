#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
#include "yacpar.h"

int main()
{
  int ierror;
  int i, j;
  int rank;
  int npes;
  int argc;
  int flag;

  double *send_buffer;
  double *recv_buffer;

#ifdef __with_MPI
  MPI_Status lstatus;
#endif

  int num = 256;
  int nMessages = 3;

  char **argv;

  send_buffer = malloc ( num * sizeof(send_buffer[0]) );
  recv_buffer = malloc ( num * sizeof(recv_buffer[0]) );

  for (i=0; i<num; i++) {
    send_buffer[i] = 0;
    recv_buffer[i] = 0;
  }
#ifdef __with_MPI
  ierror = MPI_Initialized ( &flag );

  if ( flag == 0 )
    ierror = MPI_Init ( &argc, &argv );
      
  ierror = MPI_Comm_rank ( MPI_COMM_WORLD, &rank );
  ierror = MPI_Comm_size ( MPI_COMM_WORLD, &npes );
#else
  rank = 0;
  npes = 1;
#endif
  printf("%i %i \n", rank, npes); 

#ifdef __with_MPI
  if ( rank == 0 ) {
    for (j=0; j<nMessages; j++ ) {
      for (i=0; i<num; i++) {
	send_buffer[i] = j * 1000 + i;
      }
      ierror = yac_bsend ( send_buffer, 256, MPI_DOUBLE_PRECISION, 1, j, MPI_COMM_WORLD );
    }
  }
  else if ( rank == 1 ) {
    for (j=0; j<nMessages; j++ ) {
      ierror = MPI_Recv ( recv_buffer, 256, MPI_DOUBLE_PRECISION, 0, j, MPI_COMM_WORLD, &lstatus);
      for (i=0; i<num; i++) {
	printf ("%i, %i, %f \n", rank, i, recv_buffer[i]);
      }
    }
  }

  if ( !flag )
    ierror = MPI_Finalize();
#endif

}
