#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <stdlib.h>
#include <stdio.h>
#ifdef USE_MPI
#include <mpi.h>
#include "yacpar.h"
#endif
#include "exchange.h"
#include "fields.h"
#include "event.h"
#include "utils.h"

static struct coupling_field *fptr;
static struct source    sptr;
static struct target    tptr;

static int n_send;
static int n_recv;

static int source_rank;

static int i, n, m;

static int nbr_points;
static int nbr_bundles;

static int lag;

static double * recv_buffer;
static double * send_buffer;

static struct target *target_locs;
static struct source *source_locs;

static double dummy = -151169.0;

/* Debughandling */

static int DEBUG = 1;
static int DEBUG_LEVEL = 2;

/* Return code for error handling */

static int len;
static int ierr;

/* Logical to activate MPI_Send/MPI_Recv behind the put/get */

static int action;

#ifdef USE_MPI
static int initag = 1000000;
static MPI_Status rstatus;
static MPI_Status wstatus;

static int msgtag;
static int idx;

static int const msg_len = 3;
static int msg_to_tgt[3];
static int * msg_fm_src;
#endif

/** \file index_exchange.c
  * \brief Data exchange (put and get) based on \ref index_search 
 **/

/* ---------------------------------------------------------------------- */

/** \brief Sending of data based on \ref index_search 
  *
  *  This routine is not yet tested. non-MPI is not yet supported.
 **/

int yac_get ( int const field_id,
              int const nbr_hor_points,
              int const nbr_vrt_bundles,
              double *recv_field,
              int    *info ) {

  int ierror = 0;

#ifdef USE_MPI

  static MPI_Request *lrequests = NULL;
  static MPI_Request lrequest;

  *info = 0;

  /* --------------------------------------------------------------------
     TODO: Check field id and return if field was not declared.
     -------------------------------------------------------------------- */

  fptr = unique_id_to_pointer(field_id);

  /* --------------------------------------------------------------------
     Check event
     -------------------------------------------------------------------- */

  action = event_check ( fptr->event_id );

  if ( DEBUG == 1 && DEBUG_LEVEL > 1 )
    printf ( "%i : get action for event %i %i %i %i %i \n",
             global_rank, fptr->event_id,
             get_event_time_step(fptr->event_id),
             get_event_elapsed_time(fptr->event_id),
             get_event_delta_time(fptr->event_id), action );

  if ( action == NONE ) return ierror;

  /* --------------------------------------------------------------------
     First check whether this process has to receive data from someone else
     -------------------------------------------------------------------- */

  n_recv = 0;

  target_locs = fptr->target_locs;

  if ( target_locs != NULL ) {
    for ( i = 0; i < fptr->target_loc_size; i++ ) {
      if ( target_locs[i].source_list_len > 0 ) n_recv++;
      else return ierror;
    }
  }

  if ( n_recv == 0 ) return ierror;

  lrequests = malloc ( n_recv * sizeof(lrequests[0]));

  msg_fm_src = malloc ( msg_len * n_recv * sizeof(msg_fm_src[0]) );

  /* --------------------------------------------------------------------
     Post Receives of header messages
     -------------------------------------------------------------------- */

  for ( n = 0; n < fptr->target_loc_size; n++ ) {

    tptr = target_locs[n];

    if ( tptr.source_list_len > 0 ) {

      msgtag = initag + 1000 * fptr->global_field_id;

      if ( DEBUG == 1 && DEBUG_LEVEL > 1 )
        printf ( "%i irecv : tag %i length %i from %i\n",
                 global_rank, msgtag, msg_len, tptr.source_rank);

      ierr = MPI_Irecv ( msg_fm_src+idx*msg_len+n, msg_len, MPI_INT,
                         tptr.source_rank, msgtag, global_comm, &lrequest );
      lrequests[n] = lrequest;
    }
  }

  /* --------------------------------------------------------------------
     Loop over the number of send operation (determined during the search)
     -------------------------------------------------------------------- */

  nbr_points = nbr_hor_points * nbr_vrt_bundles;

  for ( i = 0; i < nbr_points; i++ ) recv_field[i] = dummy;

  for ( n = 0; n < n_recv; n++ ) {

    ierr = MPI_Waitany ( n_recv, lrequests, &idx, &wstatus );

    len         = msg_fm_src[idx*msg_len+0];
    nbr_bundles = msg_fm_src[idx*msg_len+1];

    if ( nbr_bundles != nbr_vrt_bundles ) {
      printf ( "Number of bundles does not match! %i != %i \n",
               nbr_bundles, nbr_vrt_bundles );
      ierr = MPI_Abort ( global_comm, 1 );
    }

    /* ------------------------------------------------------------------
       Receive and store lists except empty lists
       ------------------------------------------------------------------ */

    if ( len > 0 ) {

      tptr = target_locs[idx];

      recv_buffer = malloc ( len * nbr_vrt_bundles * sizeof(recv_buffer[0]) );

      if ( ierr > 0 ) {
        printf ( "Error allocating receive buffer for field id %i \n", field_id );
        ierr = MPI_Abort ( global_comm, 1 );
      }

      source_rank = wstatus.MPI_SOURCE;
      msgtag      = wstatus.MPI_TAG + 1;

      if ( tptr.source_rank != msg_fm_src[idx*msg_len+2] ) {
        printf ("Error: Messages got mixed up %i %i \n",
                tptr.source_rank, msg_fm_src[idx*msg_len+2] );
        ierr = MPI_Abort ( global_comm, 1 );
      }

      ierr = MPI_Recv ( recv_buffer, len*nbr_vrt_bundles, MPI_DOUBLE,
                        source_rank, msgtag, global_comm, &rstatus );

      /* ----------------------------------------------------------------
         Scatter data into user buffer. Note that only internal values
         get updated. The coupling routines do not work on the halos!
         ---------------------------------------------------------------- */

      for ( m = 0; m < nbr_vrt_bundles; m++ ) {
        for (  i = 0; i < len; i++ ) {
          recv_field[m*nbr_hor_points+tptr.source_list[i]] = recv_buffer[m*len+i];
          if ( DEBUG == 1 && DEBUG_LEVEL > 1 )
            printf ( "%i  extract from %i : %i %e \n",
                     global_rank, source_rank, tptr.source_list[i],
                     recv_buffer[m*len+i] );
        }
      }

      free (recv_buffer);
    }
  }

  *info = 1;

  free ( lrequests );
  free ( msg_fm_src );

#else
  printf ("MPI support is still missing. I have not done anything and return.\n");
#endif

  return ierror = 0;
}

/* ---------------------------------------------------------------------- */

/** \brief Receiving of data based on \ref index_search 
  *
  *  This routine is not yet tested. non-MPI is not yet supported.
 **/
int yac_put ( int const field_id,
              int const nbr_hor_points,
              int const nbr_vrt_bundles,
              double * send_field ) {

  int ierror = 0;

#ifdef USE_MPI

  int coupling   = 0;
  int end_of_run = 0;
  double weight;

  /* --------------------------------------------------------------------
     TODO: Check field id and return if field was not declared.
     -------------------------------------------------------------------- */

  fptr = unique_id_to_pointer(field_id);

  /* --------------------------------------------------------------------
     First check whether this process has to send data to someone else
     -------------------------------------------------------------------- */

  n_send = 0;

  source_locs = fptr->source_locs;
  n_send = fptr->source_loc_size;

  if ( n_send == 0 ) return ierror;

  /* --------------------------------------------------------------------
     Store data for averaging and/or accumulation
     -------------------------------------------------------------------- */

  if ( get_event_time_operation(fptr->event_id) != INSTANT ) {

    if ( fptr->send_field_acc == NULL ) {
      fptr->send_field_acc = malloc ( nbr_points  * sizeof(fptr->send_field_acc[0]) );
      fptr->accumulation_count = 0;
      for ( m = 0; m < nbr_vrt_bundles; m++ ) {
        for ( i = 0; i < nbr_hor_points; i++ ) {
          fptr->send_field_acc[m*nbr_hor_points+i] = 0.0;
        }
      }
    }
    for ( m = 0; m < nbr_vrt_bundles; m++ ) {
      for ( i = 0; i < nbr_hor_points; i++ ) {
        fptr->accumulation_count = fptr->accumulation_count + 1;
        fptr->send_field_acc[m*nbr_hor_points+i] = 
          fptr->send_field_acc[m*nbr_hor_points+i] +
          send_field[m*nbr_hor_points+i];
      }
    }
  }

  /* --------------------------------------------------------------------
     Check event
     -------------------------------------------------------------------- */

  action = event_check ( fptr->event_id );

  lag    = get_event_lag ( fptr->event_id );

  if ( action == COUPLING && end_of_run == 1 && lag > 0 ) coupling = 0;

  if ( DEBUG == 1 && DEBUG_LEVEL > 1 )
    printf ( "%i : put action for event %i %i %i %i %i \n",
             global_rank, fptr->event_id,
             get_event_time_step(fptr->event_id),
             get_event_elapsed_time(fptr->event_id),
             get_event_delta_time(fptr->event_id), action );

  if ( action == NONE ) return ierror;

  /* --------------------------------------------------------------------
     Loop over the number of send operation (determined during the search)
     -------------------------------------------------------------------- */

  for ( n = 0; n < n_send; n++ ) {

    sptr = fptr->source_locs[n];

    len         = sptr.source_list_len;

    /* ------------------------------------------------------------------
       Send data except of empty lists
       ------------------------------------------------------------------ */

    if ( len > 0 ) {

      if ( coupling > 0 ) {

        send_buffer = malloc ( len * nbr_vrt_bundles * sizeof(send_buffer[0]) );

        if ( ierr > 0 ) {
          printf ("Error allocating send buffer for field id %i \n", field_id );
          ierr = MPI_Abort ( global_comm, 1 );
        }

        /* --------------------------------------------------------------
           Gather data into a compact send buffer
           -------------------------------------------------------------- */

        if ( get_event_time_operation(fptr->event_id) == INSTANT ) {

          for ( m = 0; m < nbr_vrt_bundles; m++ ) {
            for ( i = 0; i < len; i++ ) {
              send_buffer[m*len+i] = send_field[m*nbr_hor_points+sptr.source_list[i]];
              if ( DEBUG == 1 && DEBUG_LEVEL > 1 )
                printf ( "%i  extract for %i : %e  \n",
                         global_rank, sptr.target_rank, send_buffer[m*len+i] );
            }
          }
        }

        else { // fptr->coupling.time_operation

          if ( get_event_time_operation(fptr->event_id) == AVERAGE )
            weight = 1.0 / fptr->accumulation_count;
          else
            weight = 1.0;

          for ( m = 0; m < nbr_vrt_bundles; m++ ) {
            for ( i = 0; i < len; i++ ) {
              send_buffer[m*len+i] = weight *
                fptr->send_field_acc[m*nbr_hor_points+sptr.source_list[i]];

                if ( DEBUG == 1 && DEBUG_LEVEL > 1 )
                  printf ( "%i  extract for %i : %e  \n",
                           global_rank, sptr.target_rank, send_buffer[m*len+i] );
            }
          }
        } // fptr->coupling.time_operation

        /* --------------------------------------------------------------
           Prepare and send header messages
           -------------------------------------------------------------- */

        msgtag = initag + 1000 * fptr->global_field_id;

        msg_to_tgt[0] = len;
        msg_to_tgt[1] = nbr_vrt_bundles;
        msg_to_tgt[2] = global_rank;

        ierr = yac_bsend ( msg_to_tgt, msg_len, MPI_INT,
                           sptr.target_rank, msgtag, global_comm );

        /* --------------------------------------------------------------
           Send data 
           -------------------------------------------------------------- */

        msgtag = msgtag + 1;

        ierr = yac_bsend ( send_buffer, len*nbr_vrt_bundles,
                           MPI_DOUBLE, sptr.target_rank, msgtag, global_comm );

        /* --------------------------------------------------------------
           Deallocate send buffer as the memory management is done inside
           yac_bsend 
           -------------------------------------------------------------- */

        free (send_buffer);

      } else { // coupling > 0 
          
        /* --------------------------------------------------------------
           Restart handling
           -------------------------------------------------------------- */
          
        if ( get_event_time_operation(fptr->event_id) == INSTANT ) {
        }
          /* call yac_write_restart ( send_field ) */
        else {
          /* call yac_write_restart ( fptr->send_field_acc ) */
        }
          
      } // coupling > 0 

    } // len > 0

  } // ( n = 0; n < n_send; n++ )

  /* --------------------------------------------------------------------
     Reset accumulation buffer and counter
     -------------------------------------------------------------------- */

  if ( get_event_time_operation(fptr->event_id) != INSTANT ) {
    for ( m = 0; m < nbr_vrt_bundles; m++ ) {
      for ( i = 0; i < nbr_hor_points; i++ ) {
        fptr->send_field_acc[m*nbr_hor_points+i] = 0.0;
        fptr->accumulation_count = 0;
      }
    }
  }

#else
  printf ("MPI support is still missing. I have not done anything and return.\n");
#endif

  return ierror = 0;

}
