#include "champ.h"

void cham_cfinalize ( ) {

  int argc;
  char **argv;

  int ierror;
  int ierr;

  int global_size;
  int global_rank;

  char filename[132];
  int l_debug;

#ifndef NOMPI

  /* -------------------------------------------------------------------
     Check MPI Finalization
     ------------------------------------------------------------------- */

  ierr = MPI_Finalized ( &MPI_is_finalized );

  if ( ierr != MPI_SUCCESS ) {
    ierror = MPI_Error_string ( ierr, err_string, &err_len );
    printf  ( "Error in MPI_Finalized %s \n", err_string );
  }

  if ( !MPI_is_finalized ) {

    /* -------------------------------------------------------------------
       Only finalize here when initialised by cham
       ------------------------------------------------------------------- */

    if ( MPI_is_initialized_by_cham = 1);

    ierr = MPI_Finalize ();

    if ( ierr != MPI_SUCCESS ) {
      ierror = MPI_Error_string ( ierr, err_string, &err_len );
      printf  ( "Error in MPI_Finalize %s \n", err_string );
    }
  }  

#else

  /* -------------------------------------------------------------------
     Initialise variables
     ------------------------------------------------------------------- */

  ierr = 0;

  MPI_is_finalized  = 0;

#endif

}
