#include <stdio.h>
#include <string.h>
#include "config_xml.h"
#include "yacpar.h"

void yac_init ( ) {

  char filename[132];
  int l_debug;

  /* Get the XML configuration tree */

  init_config_xml ("coupling.xml", "coupling.xsd");

#ifdef USE_MPI 

  int ierr;
  int ierror;

  int argc = 0;
  char **argv = NULL;

  l_debug = 1;

  char err_string[MPI_MAX_ERROR_STRING];

  /* -------------------------------------------------------------------
     Check MPI Initialization
     ------------------------------------------------------------------- */

  MPI_is_initialized_by_yac = 0;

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
      MPI_is_initialized_by_yac = 1;
  }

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

  MPI_is_initialized_by_yac = 0;
  MPI_is_initialized        = 0;

  if ( l_debug == 1 )
    strcpy (filename, "global_rank.log");

#endif

}
