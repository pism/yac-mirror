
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

#ifndef YACPAR_H
#define YACPAR_H

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#ifdef USE_MPI
#include <mpi.h>
#endif

#include "communicator.h"

//! derived from a copy of MPI_COMM_WORLD in yac_init
extern struct communicator * yac_world_comm;

#ifdef USE_MPI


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

 /**
  * Ensures that all send operations done with \ref yac_bsend are completed.
  * Afterwards, all memory allocated by yac_bsend is free'd.
  * \remark The user must ensure that no asynchronous receive operations are
  *         active when calling this routine. Otherwise, there is the
  *         possibility for a deadlock.
  */
  void yac_finalize_bsend(void);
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

#endif // YACPAR_H
