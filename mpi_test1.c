#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
#include <mpi.h>
#include "champ.h"

main()
{
  int ierror;
  int i, j;
  int rank;
  int npes;
  int argc;
  int flag;

  double *send_buffer;
  double *recv_buffer;
  MPI_Status lstatus;

   int num = 256;
   int nMessages = 3;
   
   
   char **argv;

   cham_init ();

   send_buffer = malloc ( num * sizeof(send_buffer[0]) );
   recv_buffer = malloc ( num * sizeof(recv_buffer[0]) );

   for (i=0; i<num; i++) {
     send_buffer[i] = 0;
     recv_buffer[i] = 0;
   }

   ierror = MPI_Initialized ( &flag );

   if ( flag == 0 )
     ierror = MPI_Init ( &argc, &argv );
      
   ierror = MPI_Comm_rank ( MPI_COMM_WORLD, &rank );
   ierror = MPI_Comm_size ( MPI_COMM_WORLD, &npes );

   printf("%i %i \n", rank, npes); 

   if ( rank == 0 ) {
     for (j=0; j<nMessages; j++ ) {
       for (i=0; i<num; i++) {
	 send_buffer[i] = j * 1000 + i;
       }
       ierror = cham_bsend ( send_buffer, 256, MPI_DOUBLE_PRECISION, 1, j, MPI_COMM_WORLD );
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

   cham_cfinalize ();
}
