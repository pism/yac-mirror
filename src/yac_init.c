#include <stdio.h>
#include <string.h>
#include "config_xml.h"
#include "yacpar.h"
#ifdef USE_MPI
#include "communicator_mpi.h" 
#endif
void yac_init ( ) {

  char filename[132];
  int l_debug;

  /* Get the XML configuration tree */

  init_config_xml ("coupling.xml", "coupling.xsd");

#ifdef USE_MPI 

  int ierr;
  int ierror;

  l_debug = 1;

  char err_string[MPI_MAX_ERROR_STRING];

  /* -------------------------------------------------------------------
     ( Check of ) MPI Initialization
     ------------------------------------------------------------------- */

  MPI_is_initialized_by_yac = 0;

  ierr = MPI_Initialized ( &MPI_is_initialized );

  if ( ierr != MPI_SUCCESS ) {
    ierror = MPI_Error_string ( ierr, err_string, &err_len );
    printf  ( "Error in MPI_Inititialized %s \n", err_string );
  }
  
  if ( MPI_is_initialized == 0 )
    MPI_is_initialized_by_yac = 1;

  /* calling MPI_Init if required and returning a copy of MPI_COMM_WORLD */

  init_mpi_comm ( &world_comm );

  /* -------------------------------------------------------------------
     Size of coupled application and rank in the coupled system
     ------------------------------------------------------------------- */

  world_rank = get_comm_rank(world_comm);

  world_size = get_comm_size(world_comm);

  if ( l_debug == 1 )
    strcpy (filename, "world_rank.log");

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
    strcpy (filename, "world_rank.log");

#endif

}
