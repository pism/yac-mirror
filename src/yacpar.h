/**
 * @file yacpar.h
 *
 * Stuff for the parallelisation of the coupler
 * --------------------------------------------
 * - variables
 * - interfaces
 * - macros
 *
 *
 * @copyright Copyright  (C)  2013 Moritz Hanke <hanke@dkrz.de>
 *                                 Rene Redler <rene.redler@mpimet.mpg.de>
 *                                 Thomas Jahns <jahns@dkrz.de>
 *
 * @version 1.0
 * @author Moritz Hanke <hanke@dkrz.de>
 *         Rene Redler <rene.redler@mpimet.mpg.de>
 *         Thomas Jahns <jahns@dkrz.de>
 */
/*
 * Keywords:
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler <rene.redler@mpimet.mpg.de>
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

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#ifdef USE_MPI
#include <mpi.h>
#endif

#include "communicator.h"

  int MPI_is_initialized;
  int MPI_is_initialized_by_yac;
  int MPI_is_finalized;

struct communicator world_comm; //! derived from a copy of MPI_COMM_WORLD in yac_init

#ifdef USE_MPI

  int world_size;
  int world_rank;

  int err_len;

  char err_string[MPI_MAX_ERROR_STRING];

/*  =======================================================================
    Interfaces USE_MPI
    ======================================================================= */

 /* -----------------------------------------------------------------------
    - buffered send
    ----------------------------------------------------------------------- */

 /** \example test_bsend.c
  *
  * These are some examples on how to use \ref yac_bsend.
  */

  int yac_bsend ( void *buf, int lenbuf, MPI_Datatype dtype,
                 int dest, int tag, MPI_Comm comm );
#endif

/* =======================================================================
   Macros
   ======================================================================= */

#define MAX(a,b) ((a) > (b) ? (a) : (b))

#define ASSERT(c) \
if (!(c)) {\
   fprintf(stderr, "### Assertion violation: %s in %s:%d\n",\
           #c, __FILE__, __LINE__);\
   abort ();\
}

#define ASSERT2(c, a, b) \
if (!(c)) {\
   fprintf(stderr, "### Assertion violation: %s (%s = %d, %s = %d) in %s:%d\n", #c, #a, a, #b, b, __FILE__, __LINE__);\
   abort();\
}
