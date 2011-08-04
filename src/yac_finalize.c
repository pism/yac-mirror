#include <stdio.h>
#include "yacpar.h"

void yac_finalize ( ) {

#ifdef __with_MPI

  int ierror;
  int ierr;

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
       Only finalize here when initialised by yac
       ------------------------------------------------------------------- */

    if ( MPI_is_initialized_by_yac == 1) {

      ierr = MPI_Finalize ();

      if ( ierr != MPI_SUCCESS ) {
	ierror = MPI_Error_string ( ierr, err_string, &err_len );
	printf  ( "Error in MPI_Finalize %s \n", err_string );
      }

    }

  }  

#else

  /* -------------------------------------------------------------------
     Initialise variables
     ------------------------------------------------------------------- */

  MPI_is_finalized  = 0;

#endif

}
