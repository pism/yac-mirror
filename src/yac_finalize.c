/**
 * @file yac_finalize.c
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
#include "yacpar.h"

void yac_finalize ( ) {

#ifdef USE_MPI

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
