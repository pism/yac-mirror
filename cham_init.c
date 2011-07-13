
void cham_init ( ) {

  int argc;
  char **argv;

  int ierror;
  int ierr;

  int err_len;
  char * err_string;

  int MPI_is_initialized;
  int MPI_was_initialized;

  MPI_comm global_comm;

  int global_size;
  int global_rank;

#ifndef NOMPI

  /* -------------------------------------------------------------------
     Check MPI Initialization
     ------------------------------------------------------------------- */

  MPI_was_initialized = 0;

  ierr = MPI_Initialized ( MPI_is_initialized );

  if ( ierr != MPI_SUCCESS ) {
    ierror = MPI_Error_string ( ierr, err_string, err_len );
    fprint  ( 'Error in MPI_Inititialized', %d \n, err_string );

  if ( MPI_is_initialized == 0 ) {

    ierr = MPI_Init ( &argc, &argv );

    if ( ierr != MPI_SUCCESS ) {
      ierror = MPI_Error_string ( ierr, err_string, err_len );
      fprint  ( 'Error in MPI_Init', %d \n, err_string );
    } else
      MPI_was_initialized = 1;
  }

  /* -------------------------------------------------------------------
     Set datatype for physical fields
     ------------------------------------------------------------------- */

  MPI_Datatype datatype = MPI_DOUBLE_PRECISION;

  /* -------------------------------------------------------------------
     Create own communicator for coupling
     ------------------------------------------------------------------- */

  ierr = MPI_Comm_dup (MPI_COMM_WORLD, global_comm);

  if ( ierr != MPI_SUCCESS ) {
    ierror = MPI_Error_string ( ierr, err_string, err_len );
    fprint  ( 'Error in MPI_Comm_dub ', %s \n, err_string );
  }

  /* -------------------------------------------------------------------
     Size of coupled application and rank in the coupled system
     ------------------------------------------------------------------- */

  ierr = MPI_Comm_rank ( global_comm, global_rank );

  if ( ierr != MPI_SUCCESS ) {
    ierror = MPI_Error_string ( ierr, err_string, err_len  );
    fprint ( 'Error in getting global rank ', %s , err_string );
  }

  ierr = MPI_Comm_size ( global_comm, global_size );

  if ( ierr /= MPI_SUCCESS ) {
    ierr = MPI_Error_string ( ierr, err_string, err_len );
    fprint ( 'Error in getting global rank ' %s \n, err_string );
  }

  if ( l_debug == 1 )
    filename = 'global_rank.log';

  /* -------------------------------------------------------------------
     Initialise list of events (move to some other place later)
     ------------------------------------------------------------------- */

  // event_init;

#else

  /* -------------------------------------------------------------------
     Initialise variables
     ------------------------------------------------------------------- */

  ierr = 0;

  if ( l_debug == 1 )
    filename = 'global_rank.log';

#endif

}
