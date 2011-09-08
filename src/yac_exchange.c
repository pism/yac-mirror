#include <stdlib.h>
#include <stdio.h>

struct target {
  int source_rank;
  int source_list_len;
  int *source_list;
  int offset;
};

struct source {
  int target_rank;
  int source_list_len;
  int * source_list;
};

struct cpl_field *fptr;
struct source    *sptr;
struct target    *tptr;

struct source * source_locs;
struct target * target_locs;

MPI_Status rstatus;
MPI_Status wstatus;

int msgtag;
int idx;

int msg_len = 3;
int msg_to_tgt[msg_len];
int * msg_fm_src;

int n_send;
int n_recv;

int source_rank;

int i, n, m;
int nbr_bundles;

double * recv_buffer;
double * send_buffer;

double dummy = -151169.0;

/* Return code for error handling */

char * err_string;
int len;
int ierr;

/* Logical to activate MPI_Send/MPI_Recv behind the put/get */

int action;

/* ---------------------------------------------------------------------- */

int yac_get ( int      field_id,
              int *    field_shape,
              double * recv_field,
              int *    info ) {

  static MPI_Request *lrequests = NULL;

  int ierror = 0;

  info = 0;

  /* --------------------------------------------------------------------
     Check field id and return if field was not declared.
     -------------------------------------------------------------------- */

  if ( field_id < 1 ||  field_id > nbr_ICON_fields ) return ierror;

  if ( cpl_fields[field_id]%l_field_status == 0 )  return ierror;

  /* --------------------------------------------------------------------
     Check event
     -------------------------------------------------------------------- */

  fptr = cpl_fields[field_id];

  action = event_check ( fptr->event_id );

  if ( debug == 1 && debug_level > 1 )
    printf ( "%i : get action for event %i %i %i %i %i \n",
             ICON_global_rank, fptr%event_id,
             events[fptr->event_id].time_step,
             events[fptr->event_id].elapsed_time,
             events[fptr->event_id].delta_time, action );

  if ( action == 0 ) return ierror;

  /* --------------------------------------------------------------------
     First check whether this process has to receive data from someone else
     -------------------------------------------------------------------- */

  n_recv = 0;

  if ( target_locs != NULL ) {
    for (  i = 0; SIZE(target_locs); i++  ) {
      if ( target_locs[i].source_list_len > 0 ) n_recv++;
      else return ierror;
    }
  }

  if ( n_recv == 0 ) return ierror;

  lrequests = malloc ( n_recv);

  msg_fm_src = malloc ( msg_len * n_recv);

  /* --------------------------------------------------------------------
     Post Receives of header messages
     -------------------------------------------------------------------- */

  for ( n = 0; size(target_locs); n++ ) {

    tptr = target_locs[n];

    if ( tptr->source_list_len > 0 ) {

      msgtag = initag + 1000 * fptr->global_field_id;

      if ( debug == 1 && debug_level > 1 )
        printf ( "%i irecv : tag %i length %i from %i\n",
                 ICON_global_rank, msgtag, msg_len, tptr->source_rank);

      ierr = MPI_Irecv ( msg_fm_src(1,n), msg_len, MPI_INTEGER,
                         tptr->source_rank, msgtag, ICON_comm_active, lrequests[n] );
    }
  }

  /* --------------------------------------------------------------------
     Loop over the number of send operation (determined during the search)
     -------------------------------------------------------------------- */

  size =  (field_shape[1]-field_shape[0]+1)*field_shape[2];

  for ( i = 0; i < size; i++ ) recv_field[i] = dummy;

  for ( n = 0; n < n_recv; n++ ) {

    ierr = MPI_Waitany ( n_recv, lrequests, idx, wstatus, ierr );

    len         = msg_fm_src[idx*msg_len+0];
    nbr_bundles = msg_fm_src[idx*msg_len+1];

    /* ------------------------------------------------------------------
       Receive and store lists except empty lists
       ------------------------------------------------------------------ */

    if ( len > 0 ) {

      tptr = target_locs[idx];

      recv_buffer = malloc ( len * nbr_bundles );

      if ( ierr > 0 ) {
        printf ( "Error allocating receive buffer for field id %i \n", field_id );
        ierr = MPI_Abort ( ICON_comm, 1, ierr );
      }

      source_rank = wstatus.MPI_SOURCE;
      msgtag      = wstatus.MPI_TAG + 1;

      if ( tptr->source_rank != msg_fm_src[idx*msg_len+2] ) {
        printf ("Error: Messages got mixed up %i %i \n",
                tptr->source_rank, msg_fm_src[idx*msg_len+2] );
        ierr = MPI_Abort ( ICON_comm, 1, ierr );
      }

      ierr = MPI_Recv ( recv_buffer, len*nbr_bundles, datatype,
                        source_rank, msgtag, ICON_comm_active, rstatus );

      /* ----------------------------------------------------------------
         Scatter data into user buffer. Note that only internal values
         get updated. The coupling routines do not work on the halos!
         ---------------------------------------------------------------- */

      if ( nbr_bundles != field_shape[2] ) {
        printf ( "Number of bundles does not match! %i != %i \n",
                 nbr_bundles, field_shape[2] );
        ierr = MPI_Abort ( ICON_comm, 1, ierr );
      }

      for ( m = 0; m < nbr_bundles; m++ ) {
        for (  i = 0; i < len; i++ ) {
          recv_field[tptr->source_list[i]][m] = recv_buffer[i][m];
          if ( debug == 1 && debug_level > 1 )
            printf ( "%i  extract from %i : %i %i \n",
                     ICON_global_rank, source_rank, tptr->source_list[i],
                     recv_buffer[i][m] );
        }
      }

      free (recv_buffer);
    }
  }

  info = 1;

  free ( lrequests );
  free ( msg_fm_src );
}

/* ---------------------------------------------------------------------- */

int yac_put ( int      field_id,
              int *    field_shape,
              double * send_field ) {

  int coupling   = 0;
  int end_of_run = 0;
  double weight;

  int ierror = 0;

  /* --------------------------------------------------------------------
     Check field id and return if field was not declared.
     -------------------------------------------------------------------- */

  if ( field_id < 0 || field_id > nbr_ICON_fields-1 ) return ierror;

  if ( cpl_fields[field_id].field_status == 0 ) return ierror;

  /* --------------------------------------------------------------------
     First check whether this process has to send data to someone else
     -------------------------------------------------------------------- */

  if ( target_locs != NULL )
    n_send = SIZE(target_locs);
  else
    return ierror;

  if ( n_send == 0 ) return ierror;

  fptr = cpl_fields[field_id];

  hsize = field_shape[1]-field_shape[0]+1;

  /* --------------------------------------------------------------------
     Store data for averaging and/or accumulation
     -------------------------------------------------------------------- */

  if ( fptr->coupling.time_operation != cpl_field_none ) {

    if ( fptr->send_field_acc == NULL ) {
      fptr->send_field_acc = malloc ( size );
      fptr->accumulation_count = 0;
      for ( m = 0; m < nbr_bundles; m++ ) {
	for (  i = 0; i < hsize; i++ ) {
	  fptr->send_field_acc[m*hsize+i] = 0.0;
	}
      }
    }
    for ( m = 0; m < nbr_bundles; m++ ) {
      for (  i = 0; i < hsize; i++ ) {
	fptr%accumulation_count   = fptr%accumulation_count + 1;
	fptr%send_field_acc[m*hsize+i] = fptr%send_field_acc[m*hsize+i] + send_field[m*hsize+i];
      }
    }
  }

  /* --------------------------------------------------------------------
     Check event
     -------------------------------------------------------------------- */

  action = event_check ( fptr->event_id );

  if ( action == 1 && end_of_run == 1 && fptr->coupling.lag > 0 ) coupling = 0;

  if ( debug == 1 && debug_level > 1 )
    printf ( "%i : put action for event %i %i %i %i %i \n",
             ICON_global_rank, fptr%event_id,
             events[fptr->event_id].time_step,
             events[fptr->event_id].elapsed_time,
             events[fptr->event_id].delta_time, action );

  if ( action == 0 ) return ierror;

  /* --------------------------------------------------------------------
     Loop over the number of send operation (determined during the search)
     -------------------------------------------------------------------- */

  for ( n = 0; n < n_send; n++ ) {

    sptr = source_locs[n];

    len         = sptr->source_list_len;
    nbr_bundles = field_shape[2];

    /* ------------------------------------------------------------------
       Send data except of empty lists
       ------------------------------------------------------------------ */

    if ( len > 0 ) {

      if ( coupling > 0 ) {

<<<<<<< HEAD
	send_buffer = malloc ( len * nbr_bundles );

	if ( ierr > 0 ) {
	  printf ("Error allocating send buffer for field id %i \n", field_id );
	  ierr = MPI_Abort ( ICON_comm, 1 );
	}

	/* --------------------------------------------------------------
	   Gather data into a compact send buffer
	   -------------------------------------------------------------- */

	if (  fptr->coupling.time_operation == cpl_field_none ) {

	  for ( m = 0; m < nbr_bundles; m++ ) {
	    for ( i = 0; i < len; i++ ) {
	      send_buffer[m*len+i] = send_field[m*hsize+sptr->source_list[i]];
	      if ( debug == 1 && debug_level > 1 )
		printf ( "%i  extract for %i : %i  \n",
			 ICON_global_rank, sptr%target_rank, send_buffer[m*len+i] );
	    }
	  }
	}

	else { // fptr->coupling.time_operation

	  if (  fptr->coupling.time_operation == cpl_field_avg )
	    weight = 1.0 / fptr->accumulation_count;
	  else
	    weight = 1.0;

	  for ( m = 0; m < nbr_bundles; m++ ) {
	    for ( i = 0; i < len; i++ ) {
	      send_buffer[m*len+i] = weight * fptr->send_field_acc[m*hsize+sptr->source_list[i]];

		if ( debug == 1 && debug_level > 1 )
		  printf ( "%i  extract for %i : %i  \n",
			   ICON_global_rank, sptr%target_rank, send_buffer[m*len+i] );
	    }
	  }
	} // fptr->coupling.time_operation

	/* --------------------------------------------------------------
	   Prepare and send header messages
	   -------------------------------------------------------------- */

	msgtag = initag + 1000 * fptr->global_field_id;

	msg_to_tgt[0] = len;
	msg_to_tgt[1] = nbr_bundles;
	msg_to_tgt[2] = ICON_global_rank;

	ierr = psmile_bsend ( msg_to_tgt, msg_len, &
			      MPI_INTEGER, sptr%target_rank, msgtag, ICON_comm_active, ierr );

	/* --------------------------------------------------------------
	   Send data 
	   -------------------------------------------------------------- */

	msgtag = msgtag + 1;

	ierr = psmile_bsend ( send_buffer, len*nbr_bundles, &
			      datatype, sptr%target_rank, msgtag, ICON_comm_active, ierr );

	/* --------------------------------------------------------------
	   Deallocate send buffer as the memory management is done inside
	   psmile_bsend 
	   -------------------------------------------------------------- */

	free (send_buffer);
      }
      else { // coupling > 0 

	/* --------------------------------------------------------------
	   Restart handling
	   -------------------------------------------------------------- */

	if ( fptr->coupling%time_operation == cpl_field_none )
	  /* call yac_write_restart ( send_field ) */
	else
	  /* call yac_write_restart ( fptr->send_field_acc ) */

=======
        send_buffer = malloc ( len * nbr_bundles );

          if ( ierr > 0 ) {
            printf ("Error allocating send buffer for field id %i \n", field_id );
            ierr = MPI_Abort ( ICON_comm, 1 );
          }

          /* --------------------------------------------------------------
             Gather data into a compact send buffer
             -------------------------------------------------------------- */

          if (  fptr->coupling.time_operation == cpl_field_none ) {
          
            for ( m = 0; m < nbr_bundles; m++ ) {
              for ( i = 0; i < len; i++ ) {
                send_buffer[i][m] = send_field[sptr->source_list[i][m]];
                if ( debug == 1 && debug_level > 1 )
                  printf ( "%i  extract for %i : %i  \n",
                           ICON_global_rank, sptr%target_rank, send_buffer[i][m] );
              }
            }
          }
          
          else { // fptr->coupling.time_operation
          
            if (  fptr->coupling.time_operation == cpl_field_avg )
              weight = 1.0 / fptr->accumulation_count;
            else
              weight = 1.0;
          
            for ( m = 0; m < nbr_bundles; m++ ) {
              for ( i = 0; i < len; i++ ) {
                send_buffer[i][m] = weight * fptr->send_field_acc[sptr->source_list[i][m]];
          
              if ( debug == 1 && debug_level > 1 )
                printf ( "%i  extract for %i : %i  \n",
                         ICON_global_rank, sptr%target_rank, send_buffer[i][m] );
              }
            }
          } // fptr->coupling.time_operation
          
          /* --------------------------------------------------------------
             Prepare and send header messages
             -------------------------------------------------------------- */

          msgtag = initag + 1000 * fptr->global_field_id;
          
          msg_to_tgt[0] = len;
          msg_to_tgt[1] = nbr_bundles;
          msg_to_tgt[2] = ICON_global_rank;
          
          ierr = psmile_bsend ( msg_to_tgt, msg_len,
                                MPI_INTEGER, sptr%target_rank, msgtag,
                                ICON_comm_active, ierr );
          
          /* --------------------------------------------------------------
             Send data 
             -------------------------------------------------------------- */
          
          msgtag = msgtag + 1;
          
          ierr = psmile_bsend ( send_buffer, len*nbr_bundles, 
                                datatype, sptr%target_rank, msgtag,
                                ICON_comm_active, ierr );
          
          /* --------------------------------------------------------------
             Deallocate send buffer as the memory management is done inside
             psmile_bsend 
             -------------------------------------------------------------- */
          
          free (send_buffer);

      } else { // coupling > 0 
          
          /* --------------------------------------------------------------
             Restart handling
             -------------------------------------------------------------- */
          
          if ( fptr->coupling%time_operation == cpl_field_none )
            /* call yac_write_restart ( send_field ) */
          else
            /* call yac_write_restart ( fptr->send_field_acc ) */
          
      } // coupling > 0 

    } // len > 0

  } // ( n = 0; n < n_send; n++ )

  /* --------------------------------------------------------------------
     Reset accumulation buffer and counter
     -------------------------------------------------------------------- */

  if ( fptr->coupling.time_operation != cpl_field_none ) {
    for ( m = 0; m < nbr_bundles; m++ ) {
      for ( i = 0; i < hsize; i++ ) {
	fptr->send_field_acc[m*hsize+i] = 0.0;
	fptr->accumulation_count = 0;
      }
    }
  }
}
