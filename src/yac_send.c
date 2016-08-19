/**
 * @file yac_send.c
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
 * URL: https://doc.redmine.dkrz.de/YAC/html/index.html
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

//#define DEBUG
//#define VERBOSE_COMM
#define ASSERTION_CHECK

/* ---------------------------------------------------------------------
   Copyright 2006-2010, NEC Europe Ltd., London, UK.
   All rights reserved. Use is subject to OASIS4 license terms.
   --------------------------------------------------------------------- */

#include <inttypes.h>
#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "yacpar.h"

/* -----------------------------------------------------------------------

   Local parameters :

   n_to_free = Number of message buffers from which is freed
   dfree     = Length of buffers allocated from which is freed
   N_HASH    = Number of hash values

   ----------------------------------------------------------------------- */

#ifdef DEBUG
#   define n_to_free 0
#else
#   define n_to_free 64
#endif /* DEBUG */

#define dfree  64*2048
#define N_HASH 16 /* Test these value with OpenMPI */

/* -----------------------------------------------------------------------

   Local variables :

   requests  = List of MPI_Isend requests
               Dimension: request [max_alloc]
   buffers   = List of MPI_Isend buffers
               Dimension: buffers [max_alloc]
   lengths   = Lengths of MPI_Isend buffers
               Dimension: lengths [max_alloc]

   max_alloc = Dimension of "requests", "buffers" and "lengths"
   nalloc    = Number of currently used requests in "requests", "buffers"
               and "lengths".

   dalloc    = Total number of allocated data in Bytes.

   ----------------------------------------------------------------------- */

#ifdef USE_MPI

static double dalloc = 0.0;

static MPI_Request   *requests = NULL;
static void         **buffers = NULL;
static long long     *lengths = NULL;
static int           nalloc = 0, max_alloc = 0;
static int           ierror  = 0;

int length_of_type;

MPI_Datatype * datatypes2mpi;

/* -----------------------------------------------------------------------
   - routines used by buffered send
   ----------------------------------------------------------------------- */

static   void   error_in_testany (int imin, int ind, int error);
static   int    free_buffers (long long len_bytes, int free_memory);
static   int    release_buffer (int i, long long len_bytes, int *imin,
                                int free_memory);

/* ----------------------------------------------------------------------- */

int yac_bsend ( void *buf, int lenbuf, MPI_Datatype dtype,
                int dest, int tag, MPI_Comm comm )

/* Input parameters:

      void, Intent (In)               :: buf (*)  Message buffer to be sent

      Integer, Intent (In)            :: lenbuf   Length of the buffer (of type "dtype") to be sent.

      Integer, Intent (In)            :: dtype    Supported Datatype of buffer

      Integer, Intent (In)            :: dest     Destination of message.

      Integer, Intent (In)            :: tag      Message tag to be used

      Integer, Intent (In)            :: comm

      Communicator

  Return values:

      Integer, Intent (Out)           :: ierror

      Returns the error code of yac_bsend:
              ierror = 0 : No error
              ierror > 0 : Severe error

  Description:

   Subroutine "buffered_bsend" performs a buffered send.
   It allocates a message buffer of the length "lenbuf",
      copies buf(1:lenbuf) into this message buffer and
      sends  this message to the destination process using
      non-blocking sends.

  Files used

         <stdio.h>
         <stddef.h>
         <stdlib.h>
         <string.h>

         "mpi.h"

  Revision history

      Date      Programmer    Action
  -----------   ----------    -----------
  06 Jul 2003  H. Ritzdorf   created for OASIS4
  01 Jun 2011  R. Redler     modified for YAC

 ---------------------------------------------------------------------- */

{
   long long len_bytes; /* Message length in Bytes */

   MPI_Type_size ( dtype, &length_of_type );

   len_bytes = lenbuf * length_of_type;

#ifdef VERBOSE_COMM

   fprintf (stdout, "-> %d; tag %d comm %d lenbuf %d %lld\n",
            dest, tag, (int) comm, lenbuf, len_bytes);
   fflush (stdout);
#else /* VERBOSE_COMM */

#ifdef DEBUG
   if (lenbuf < 1) {
      int rank;
      MPI_Comm_rank (comm, &rank);
      fprintf (stderr, "(%d)-> yac_bsend: dest = %d, tag = %d, comm %d, lenbuf %d\n",
               rank, dest, tag, comm, lenbuf);
   }
#endif /* DEBUG */
#endif /* VERBOSE_COMM */

/* =======================================================================
   Special case : Can the message be sent by mpi_send ?
   ======================================================================= */

#ifdef HAVE_SEND_LENBUF

   if (len_bytes <= HAVE_SEND_LENBUF) {
      ierror = MPI_Send (buf, lenbuf, dtype,
                              dest,   tag,   comm);

      return ierror;
   }

#else  /* HAVE_SEND_LENBUF */

/* =======================================================================
   Special case : Empty message
   ======================================================================= */

   if (lenbuf <= 0) {
      MPI_Request lrequest;

      ierror = MPI_Isend (buf, (int) lenbuf, dtype,
                          dest, tag, comm, &lrequest);

      if (ierror != MPI_SUCCESS) return ierror;

      ierror = MPI_Request_free (&lrequest);
      return ierror;
   }
#endif /* HAVE_SEND_LENBUF */

/* =======================================================================
   Send message using non blocking send

   ======================================================================= */

   /* Look for a free message buffer.
      (i) Control message buffers allocated

      buffers (i) = reference address
      lengths (i) = size of buffer allocated
   */

   {
      int imin = -1;
      int free_memory = nalloc > n_to_free || dalloc > dfree;

      if (free_memory) {
         imin = free_buffers (len_bytes, free_memory);
         ASSERT2 (imin < nalloc, imin, nalloc)
      }

   /* ==============================================================
      Send message

      imin = -1 : Allocate message buffer
                  Otherwise, use old message buffer
      ============================================================== */

      if (imin == -1) {
         if (nalloc == max_alloc) {
            register int i;
            max_alloc += 32;
            if (nalloc == 0) {
               requests = (MPI_Request *) malloc (max_alloc * sizeof(MPI_Request));
               buffers  = (void **)     malloc (max_alloc * sizeof(void *));
               lengths  = (long long *) malloc (max_alloc * sizeof(long long));
            }
            else {
               requests = (MPI_Request *) realloc (requests, max_alloc * sizeof(MPI_Request));
               buffers  = (void **)       realloc (buffers, max_alloc * sizeof(void *));
               lengths  = (long long *)   realloc (lengths, max_alloc * sizeof(long long));
            }

            if (! requests || ! buffers || ! lengths) {
               fprintf (stderr, "pmsile_bsend: Cannot allocate %lu bytes in order to allocate requests\n",
                  (unsigned long)(max_alloc*(sizeof(MPI_Request)+sizeof(void *)+sizeof(long long))));
               ierror = MAX (1307, MPI_ERR_LASTCODE+10);
               return ierror;
            }

            /* Initialise newly allocated parts of control vectors */
// #pragma vdir vector
            for (i=nalloc; i < max_alloc; i++) {
               requests[i] = MPI_REQUEST_NULL;
               buffers[i] = (void *) NULL;
               lengths[i] = 0;
            }
         }

         /* Allocate a new buffer */

allocate_buffer:
         buffers [nalloc] = (void *) malloc (len_bytes);
         if (buffers [nalloc] == NULL) {
            if (! free_memory) {
               /* Try to free buffers */
               free_memory = 1;
               imin = free_buffers (len_bytes, free_memory);
               if (imin == -1) goto allocate_buffer;
               ASSERT2 (imin < nalloc, imin, nalloc)
            } else {
               fprintf (stderr, "pmsile_bsend: Cannot allocate %lld bytes in order to send buffer\n",
                        len_bytes);
               ierror = MAX (1307, MPI_ERR_LASTCODE+10);
               return ierror;
            }
         } else {
            /* Store data of buffer newly allocated */

            imin = nalloc;
            nalloc ++;
            dalloc += len_bytes;
            lengths [ imin] = len_bytes;
         }
      }

      /* Internal Control */

      ASSERT2 (imin < nalloc, imin, nalloc)
      ASSERT (imin >= 0)
      ASSERT (lengths[imin] >= len_bytes)
      ASSERT (requests[imin] == MPI_REQUEST_NULL)

      /* Copy and send message */

      memcpy (buffers[imin], buf, (size_t) len_bytes);

      ierror = MPI_Isend (buffers[imin], lenbuf, dtype,
                          dest, tag, comm, &requests[imin]);

      return ierror;
   }
}


/* =========================================================================
   Look for an appropriate buffer and free buffers.

   Input Arguments:

   len_bytes   = (Minimal) Length of an appropriate buffer.
   free_memory = Should the memory be freed ?

   Function "free_buffers" returns the index of an appropriate buffer
   if such an buffer is found.
   Otherwise, -1 is returned.
   ========================================================================= */

static int free_buffers (long long len_bytes, int free_memory)
{
   int imin = -1;
   int ibeg = 0;
   int error, flag;
   MPI_Status lstatus;

   /* --------------------------------------------------------------
      Look within the requests which are already fulfilled
      -------------------------------------------------------------- */

   while (ibeg < nalloc) {
      register int i;

// #pragma vdir vector
      for (i=ibeg; i < nalloc; i++) {
         if (requests [i] == MPI_REQUEST_NULL) break;
      }

      if (i >= nalloc) break;

      ibeg = release_buffer (i, len_bytes, &imin, free_memory);
      if (imin >= 0 && lengths[imin] == len_bytes) {
         return imin;
      }

   } /* end while */

   /* All buffers are controlled
      If a valid buffer IMIN was found, send message */

   if (imin != -1) return imin;

   /* ------------------------------------------------
      Look in requests which are not already fulfilled
      ------------------------------------------------ */

   ibeg = 0;

   while (ibeg < nalloc) {
      int ind;
      error = MPI_Testany (nalloc-ibeg, requests+ibeg, &ind, &flag,
                           &lstatus);
      if (error != MPI_SUCCESS) {
         error_in_testany (ibeg, ind, error);
         return imin;
      }

      /* no request fulfilled ? */


      if (! flag || ind == MPI_UNDEFINED) return imin;

      /* Request ibeg+ind was finished */

      ind = ibeg + ind;

      /* Control MPI function */

      ASSERT (requests[ind] == MPI_REQUEST_NULL)

      ibeg = release_buffer (ind, len_bytes, &imin, free_memory);
      /* if (lengths[imin] == len_bytes && ! free_memory) return imin; */
      if (imin >= 0 && lengths[imin] == len_bytes) return imin;
   }

   return imin;
}

/* =========================================================================
   Release buffer with index I

   Arguments:

   i           = Index of buffer to be freed.
   len_bytes   = Length of buffer required to be sent.
   imin        = Index of the buffer which is free and
                 whose size if greater than "len_bytes".
   free_memory = Should the memory be freed ?

   Returns next index to be controlled; i.e. it returns
    (*) I if buffer with index I was removed and
        the index was filled by the last buffer
    (*) I++ otherwise.
   ========================================================================= */

static int release_buffer (int i, long long len_bytes, int *imin,
                           int free_memory)
{
  ASSERT (0 <= i && i < nalloc)
  ASSERT (i != *imin)

   if (lengths [i] < len_bytes ||
       (*imin >= 0 && lengths[i] >= lengths[*imin])) {

      /* Buffer is too small or too large */

      if (free_memory) {
         free (buffers[i]);

         dalloc -= lengths [i];
         nalloc --;

         buffers [i] = buffers [nalloc];
         lengths [i] = lengths [nalloc];

         requests [i] = requests [nalloc];

#ifdef ASSERTION_CHECK
         /* for the Assertions */
         requests [nalloc] = MPI_REQUEST_NULL;
#endif
      } else i++;
   } else if (free_memory && *imin >= 0) {
      /* ... Buffer "I" is smaller than buffer "*IMIN".
             Release buffer "*IMIN" */

      ASSERT2 (*imin < nalloc, *imin, nalloc)
      ASSERT (*imin >= 0)
      ASSERT (lengths[*imin] >= len_bytes)
      ASSERT (requests [*imin] == MPI_REQUEST_NULL)
      ASSERT (requests [i]     == MPI_REQUEST_NULL)

      free (buffers[*imin]);

      dalloc -= lengths [*imin];
      nalloc --;

      /* Replace entry *imin */

      buffers [*imin] = buffers [i];
      lengths [*imin] = lengths [i];

      /* Move last entry */

      buffers [i] = buffers [nalloc];
      lengths [i] = lengths [nalloc];

      requests [i] = requests [nalloc];

#ifdef ASSERTION_CHECK
      /* for the Assertions */
      requests [nalloc] = MPI_REQUEST_NULL;
#endif
   } else {
      *imin = i;
      i++;
   }

   ASSERT2 (*imin < nalloc, *imin, nalloc)

   return i;
}

/* =========================================================================
   Error in MPI_Testany
   Used for internal debugging and
   some MPI implementations had problems with MPI_Testany ()
   ========================================================================= */

static void error_in_testany (int ibeg, int ind, int error)
{
   register int i;
   fprintf (stderr, "\nError in MPI_Testany () called form yac_bsend: error %d\n",
            error);
#if SIZEOF_MPI_Request == SIZEOF_void
   fprintf (stderr, "ind %d request %p nalloc %d ibeg %d:\n",
            ind, (void *)(intptr_t)requests[ind], nalloc, ibeg);
#elif SIZEOF_MPI_Request == SIZEOF_int
   fprintf (stderr, "ind %d request %d nalloc %d ibeg %d:\n",
            ind, (int)(intptr_t)requests[ind], nalloc, ibeg);
#else
   fprintf (stderr, "ind %d nalloc %d ibeg %d:\n",
            ind, nalloc, ibeg);
#endif

   for (i=0; i < nalloc; i++) {
#if SIZEOF_MPI_Request == SIZEOF_void
      fprintf (stderr, "i = %d, start 0x%p len %lld, request %p\n",
               i, buffers [i], lengths [i], (void*)(intptr_t)requests[i]);
#elif SIZEOF_MPI_Request == SIZEOF_int
      fprintf (stderr, "i = %d, start 0x%p len %lld, request %d\n",
               i, buffers [i], lengths [i], (int)requests[i]);
#else
      fprintf (stderr, "i = %d, start 0x%p len %lld\n",
               i, buffers [i], lengths [i]);
#endif
   }

   /* Set ``requests [i]'' to NULL to avoid indefinite loop */

   requests [ind] = MPI_REQUEST_NULL;
}

//taken from http://beige.ucs.indiana.edu/I590/node85.html
static void mpi_err_handler(int error_code, MPI_Comm comm) {

   if (error_code != MPI_SUCCESS) {

      int rank;

      MPI_Comm_rank(comm, &rank);

      char error_string[1024];
      int length_of_error_string, error_class;

      MPI_Error_class(error_code, &error_class);
      MPI_Error_string(error_class, error_string, &length_of_error_string);
      fprintf(stderr, "%3d: %s\n", rank, error_string);
      MPI_Error_string(error_code, error_string, &length_of_error_string);
      fprintf(stderr, "%3d: %s\n", rank, error_string);
      MPI_Abort(comm, error_code);
   }
}

void yac_finalize_bsend(void) {

  // wait until all Isend's are completed
  mpi_err_handler(MPI_Waitall(nalloc, requests, MPI_STATUSES_IGNORE),
                  MPI_COMM_WORLD);

  // free all buffers
  for (int i = 0; i < nalloc; ++i)
    free(buffers[i]);

  // free the rest of the memory
  free(requests);
  free(buffers);
  free(lengths);

  // reinitialise static data
  dalloc = 0.0;
  requests = NULL;
  buffers = NULL;
  lengths = NULL;
  nalloc = 0;
  max_alloc = 0;
  ierror = 0;
}

#endif /* USE_MPI */
