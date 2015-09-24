/**
 * @file test_bisection.c
 *
 * @copyright Copyright  (C)  2013 KDKRZ, MPI-M
 *
 * @version 1.0
 *
 * @author Moritz Hanke <hanke@dkrz.de>
 *         Rene Redler  <rene.redler@mpimet.mpg.de>
 *
 */
/*
 * Keywords:
 *
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler  <rene.redler@mpimet.mpg.de>
 *
 * URL: https://redmine.dkrz.de/doc/YAC/html/index.html
 *
 * This file is part of YAC.
 *
 * YAC is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * YAC is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with YAC.  If not, see <http://www.gnu.org/licenses/gpl.txt>.
 *
 */

#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
#include "tests.h"
#include "yacpar.h"

int main()
{
  int i;
  int rank;
  int npes;

  double *send_buffer;
  double *recv_buffer;

#ifdef USE_MPI
  MPI_Status lstatus;

  int nMessages = 3;
  int flag;
  int j;
  int ierror;
#endif

  int num = 256;

  send_buffer = malloc ( num * sizeof(send_buffer[0]) );
  recv_buffer = malloc ( num * sizeof(recv_buffer[0]) );

  for (i=0; i<num; i++) {
    send_buffer[i] = 0;
    recv_buffer[i] = 0;
  }
#ifdef USE_MPI
  ierror = MPI_Initialized ( &flag );
  if (ierror != MPI_SUCCESS) PUT_ERR("error in MPI_Initialized")

  if ( flag == 0 )
    ierror = MPI_Init ( NULL, NULL );
      
  ierror = MPI_Comm_rank ( MPI_COMM_WORLD, &rank );
  if (ierror != MPI_SUCCESS) PUT_ERR("error in MPI_Comm_rank")
  ierror = MPI_Comm_size ( MPI_COMM_WORLD, &npes );
  if (ierror != MPI_SUCCESS) PUT_ERR("error in MPI_Comm_size")
#else
  rank = 0;
  npes = 1;
#endif
#ifdef VERBOSE
  printf("%i %i \n", rank, npes); 
#endif

#ifdef USE_MPI
  if (npes == 2) {
     if ( rank == 0 ) {
       for (j=0; j<nMessages; j++ ) {
         for (i=0; i<num; i++)
            send_buffer[i] = j * 1000 + i;

         ierror = yac_bsend ( send_buffer, 256, MPI_DOUBLE_PRECISION, 1, j, MPI_COMM_WORLD );
         if (ierror != MPI_SUCCESS) PUT_ERR("error in yac_bsend")
       }
     } else if ( rank == 1 ) {
       for (j=0; j<nMessages; j++ ) {
         ierror = MPI_Recv ( recv_buffer, 256, MPI_DOUBLE_PRECISION, 0, j, MPI_COMM_WORLD, &lstatus);
         if (ierror != MPI_SUCCESS) PUT_ERR("error in MPI_Recv")

         for (i=0; i<num; i++) {
            if (recv_buffer[i] != send_buffer[i])
               PUT_ERR("error in recv_buffer")
#ifdef VERBOSE
            printf ("%i, %i, %f \n", rank, i, recv_buffer[i]);
#endif
         }
       }
     }
  } else if (npes == 1) {
    for (j=0; j<nMessages; j++ ) {
      for (i=0; i<num; i++)
         send_buffer[i] = j * 1000 + i;

      ierror = yac_bsend ( send_buffer, 256, MPI_DOUBLE_PRECISION, 0, j, MPI_COMM_WORLD );
      if (ierror != MPI_SUCCESS) PUT_ERR("error in yac_bsend")
    }

    for (j=0; j<nMessages; j++ ) {
      ierror = MPI_Recv ( recv_buffer, 256, MPI_DOUBLE_PRECISION, 0, j, MPI_COMM_WORLD, &lstatus);
      if (ierror != MPI_SUCCESS) PUT_ERR("error in MPI_Recv")

      for (i=0; i<num; i++) {
         if (recv_buffer[i] != j * 1000 + i)
            PUT_ERR("error in recv_buffer")
#ifdef VERBOSE
         printf ("%i, %i, %f \n", rank, i, recv_buffer[i]);
#endif
      }
    }
  }

  yac_finalize_bsend();

  if ( !flag ) {
    ierror = MPI_Finalize();
    if (ierror != MPI_SUCCESS) PUT_ERR("error in MPI_Finalize")
  }
#endif

  free(send_buffer);
  free(recv_buffer);

  return TEST_EXIT_CODE;
}
