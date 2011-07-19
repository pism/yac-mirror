#include <string.h>
#include "champ.h"

void cham_init ( ) {

  char filename[132];
  int l_debug;

#ifdef __with_MPI 

  int ierr;
  int ierror;

  int global_size;
  int global_rank;

  int argc;
  char **argv;

  l_debug = 1;

  char err_string[MPI_MAX_ERROR_STRING];
  MPI_Comm global_comm;

  /* -------------------------------------------------------------------
     Check MPI Initialization
     ------------------------------------------------------------------- */

  printf ("Hello Rene \n");

  MPI_is_initialized_by_cham = 0;

  ierr = MPI_Initialized ( &MPI_is_initialized );

  if ( ierr != MPI_SUCCESS ) {
    ierror = MPI_Error_string ( ierr, err_string, &err_len );
    printf  ( "Error in MPI_Inititialized %s \n", err_string );
  }
  
  if ( MPI_is_initialized == 0 ) {

    ierr = MPI_Init ( &argc, &argv );

    if ( ierr != MPI_SUCCESS ) {
      ierror = MPI_Error_string ( ierr, err_string, &err_len );
      printf  ( "Error in MPI_Init %s \n", err_string );
    } else
      MPI_is_initialized_by_cham = 1;
  }

  /* -------------------------------------------------------------------
     Set datatype for physical fields
     ------------------------------------------------------------------- */

  MPI_Datatype datatype = MPI_DOUBLE_PRECISION;

  /* -------------------------------------------------------------------
     Create own communicator for coupling
     ------------------------------------------------------------------- */

  ierr = MPI_Comm_dup (MPI_COMM_WORLD, &global_comm);

  if ( ierr != MPI_SUCCESS ) {
    ierror = MPI_Error_string ( ierr, err_string, &err_len );
    printf  ( "Error in MPI_Comm_dub %s \n", err_string );
  }

  /* -------------------------------------------------------------------
     Size of coupled application and rank in the coupled system
     ------------------------------------------------------------------- */

  ierr = MPI_Comm_rank ( global_comm, &global_rank );

  if ( ierr != MPI_SUCCESS ) {
    ierror = MPI_Error_string ( ierr, err_string, &err_len  );
    printf ( "Error in getting global rank %s \n", err_string );
  }

  ierr = MPI_Comm_size ( global_comm, &global_size );

  if ( ierr != MPI_SUCCESS ) {
    ierr = MPI_Error_string ( ierr, err_string, &err_len );
    printf ( "Error in getting global rank %s \n", err_string );
  }

  if ( l_debug == 1 )
    strcpy (filename, "global_rank.log");

  /* -------------------------------------------------------------------
     Initialise list of events (move to some other place later)
     ------------------------------------------------------------------- */

  // event_init;

#else

  /* -------------------------------------------------------------------
     Initialise variables
     ------------------------------------------------------------------- */

  l_debug = 1;

  MPI_is_initialized_by_cham = 0;
  MPI_is_initialized         = 0;

  if ( l_debug == 1 )
    strcpy (filename, "global_rank.log");

#endif

}
