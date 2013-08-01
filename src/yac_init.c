/**
 * @file yac_init.c
 *
 * @copyright Copyright  (C)  2013 Rene Redler <rene.redler@mpimet.mpg.de>
 *                                 Thomas Jahns <jahns@dkrz.de>
 *
 * @version 1.0
 * @author Rene Redler <rene.redler@mpimet.mpg.de>
 *         Thomas Jahns <jahns@dkrz.de>
 */
/*
 * Keywords:
 * Maintainer: Rene Redler <rene.redler@mpimet.mpg.de>
 *             Thomas Jahns <jahns@dkrz.de>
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
 */

#include <stdio.h>
#include <string.h>
#include "config_xml.h"
#include "yacpar.h"
#ifdef USE_MPI
#include "communicator_mpi.h"
#else
#include "communicator_local.h"
#endif

int yac_initialized_MPI;
struct communicator yac_world_comm;

void yac_init ( const char * xml_filename, const char * schema_filename ) {

  char filename[132];
  int l_debug;
  int MPI_is_initialized;

  /* Get the XML configuration tree */

  yac_xml_init_config_xml ( xml_filename , schema_filename );

#ifdef USE_MPI 

  int ierr;
  int ierror;
  int world_size, world_rank;

  l_debug = 1;

  int err_len;
  char err_string[MPI_MAX_ERROR_STRING];

  /* -------------------------------------------------------------------
     ( Check of ) MPI Initialisation
     ------------------------------------------------------------------- */

  yac_initialized_MPI = 0;

  ierr = MPI_Initialized ( &MPI_is_initialized );

  if ( ierr != MPI_SUCCESS ) {
    ierror = MPI_Error_string ( ierr, err_string, &err_len );
    printf  ( "Error in MPI_Inititialized %s \n", err_string );
  }
  
  if ( MPI_is_initialized == 0 )
    yac_initialized_MPI = 1;

  /* calling MPI_Init if required and returning a copy of MPI_COMM_WORLD */

  init_mpi_comm ( &yac_world_comm );

  /* -------------------------------------------------------------------
     Size of coupled application and rank in the coupled system
     ------------------------------------------------------------------- */

  world_rank = get_comm_rank(yac_world_comm);

  world_size = get_comm_size(yac_world_comm);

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

  init_local_comm ( &yac_world_comm );

  yac_initialized_MPI = 0;
  MPI_is_initialized        = 0;

  if ( l_debug == 1 )
    strcpy (filename, "world_rank.log");

#endif

}
