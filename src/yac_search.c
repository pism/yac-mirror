#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "utils.h"

#ifdef TEMPLATE
#include "yacpar.h"
#endif

void yac_search ( ) {
}

#ifdef TEMPLATE

  int incr    = 256;
  int msg_len = 3;

  MPI_Status *rstatus;
  MPI_Status *wstatus;

  static MPI_Request *lrequests = NULL;

  int i, j, ii, n;
  int source_list_len;
  int size;

  int source_rank;
  int msgtag;

  int comp_id;
  int grid_id;

  int grid_extent[msg_len];
  int msg_to_src [msg_len];
  int msg_to_tgt [msg_len];

  int color;
  int key;
  int index;

  int idx_range[2];

  int n_answers2recv;

  int * msg_fm_tgt; // [][]
  int * msg_fm_src; // [][]

  int * all_extents;          // [][]
  int * idx;                  // []
  int * grid_global_index;    // []
  int * grid_global_position; // []
  int * global_index_rank;    // []

  int * srcbuffer; //      []
  int * tgtbuffer; //      []

  /*   TYPE (t_grid), POINTER           :: gptr */
  /*   TYPE (t_target_struct), POINTER  :: tptr */

  int nbr_local_points; // Marker to distinguish internal from halo points

  /* Return code for error handling */

  char * err_string;
  int len;
  int ierr;
  int ierror;

  /* -------------------------------------------------------------------
     Assertion
     ------------------------------------------------------------------- */

  if ( nbr_active_grids > 1 || nbr_active_comps > 1 ) {
    printf ("More than 1 grid and component per process not yet supported.\n");
    ierr = MPI_Abort ( ICON_comm, 1);
  }

  /* -------------------------------------------------------------------
     Create a communicator which includes only active processes
     This should be moved to another place, e.g. to some end_defininition
     where we do all the preliminary steps to start the real search.
     ------------------------------------------------------------------- */

  key   = 1;
  color = 0;

  if ( nbr_active_comps > 0 && nbr_active_grids > 0 ) color = 1;

  ierr = MPI_Comm_split ( ICON_comm, color, key, ICON_comm_active );

  if ( ierr /= MPI_SUCCESS ) {
    ierror = MPI_Error_string ( ierr, err_string, len );
    printf (  "Error on rank %i %s \n", ICON_global_rank, err_string);
  }

  /* -------------------------------------------------------------------
     Important note: From here onwards for the time being we only
     support one local grid and one local component!
     ------------------------------------------------------------------- */

  grid_id = 0;
  comp_id = 0;

  gptr = grids[grid_id];

  /* Allocate memory and sort global index list that we got from ICON
     First we get rid of the halo points, next we sort the remaining
     values. The original position is kept which is later used for the
     reordering of the results.
  */

  len = gptr->grid_shape[2] - gptr%grid_shape[1] + 1;

  nbr_local_points = 0;

  size = sizeof(gptr->glob_index_rank)/sizeof(gptr->glob_index_rank[0]);

  if ( size > 0 ) {
    for ( i = 0; i < len; i++ ) {
      if ( gptr->glob_index_rank[i] == ICON_local_rank ) nbr_local_points = nbr_local_points + 1;
    }
  }
   
  /* Subsampling of internal points (w/o halo) */

  if ( nbr_local_points > 0 ) {

    malloc ( grid_global_index,    nbr_local_points * sizeof(grid_global_index[0])    );
    malloc ( grid_global_position, nbr_local_points * sizeof(grid_global_position[0]) );

    ii = 0;

    for ( i = 0; i < len; i++ ) {
      if ( gptr->glob_index_rank[i] == ICON_local_rank ) {
	grid_global_index[ii]    = gptr->grid_glob_index[i);
	grid_global_position[ii] = i;
	ii = ii + 1;
      }
    }

    len = ii;
  }

  else {

    malloc ( grid_global_index,    len * sizeof(grid_global_index[0]) );
    malloc ( grid_global_position, len * sizeof(grid_global_position[0]) );

    grid_global_index = gptr->grid_glob_index;
  }

  malloc ( idx,      len * sizeof(idx[0])      );
  malloc ( position, len * sizeof(position[0]) );
  malloc ( found,    len * sizeof(position[0]) );

  for ( i = 0; i < len; i++ ) {
    idx[i] = i;
  }

  quicksort_index (grid_global_index, len, idx);
    
  if ( l_debug == 1 && debug_level > 1 ) {
    for ( i = 0; i < len; i++ ) {
      printf ("Global indices without halo after sorting, %i, %i, %i, %i \n",
	                               i, grid_global_index[i], idx[i], grid_global_position[i] );
    }
  }

  /* -------------------------------------------------------------------
     Determine local index range
     ------------------------------------------------------------------- */

  if ( l_debug == 1 )
    printf ("nbr_active is %i %i \n", nbr_active_comps, nbr_active_grids );

  /* -------------------------------------------------------------------
     Note that multiple components and grid per process are not yet supported
     ------------------------------------------------------------------- */

  for ( comp_id = 0; comp_id < nbr_active_comps; comp_id++ ) {
    for ( grid_id = 0; grid_id < nbr_active_grids; grid_id++ ) {
      grid_extent[0] = grid_global_index[0];
      grid_extent[1] = grid_global_index[len-1];
      grid_extent[2] = component->global_comp_id; 
      if ( l_debug == 1 ) {
	printf ("extents %i, %i, %i \n", grid_extent[1], grid_extent[2], grid_extent[3] );
      }
    }
  }

  /* ------------------------------------------------------------------- */

  if ( l_debug == 1 )
    printf ( "%i : extent is %i \n", ICON_global_rank, grid_extent);

  /* -------------------------------------------------------------------
     Possibly it is wiser to store only target extents on the source
     processes rather that having source extents in all_extents as well.
     -------------------------------------------------------------------
 
     Allocate memory to store extents on all processes
     -------------------------------------------------------------------  */

  malloc ( all_extents, msg_len * ICON_global_size * sizeof(all_extents[0][0]) );

  /* Collect all extents
     ------------------- */

  ierr = MPI_Allgather ( grid_extent, msg_len, MPI_Integer,
			 all_extents, msg_len, MPI_Integer, ICON_comm_active );

  if ( l_debug == 1 && debug_level > 0 ) {
    if ( ICON_global_rank == ICON_Root ) {
      for ( i = 0; i < ICON_global_size; i++ ) {
	prinf ( "%i : all_extents, %i %i %i \n",
		all_extents[i,0],
		all_extents[i,1],
		all_extents[i,2]);
      }
    }
  }
  
  /* -------------------------------------------------------------------
     Determine range of common extent
     ------------------------------------------------------------------- */

  n_answers2recv = 0;

  for ( i = 0; i < ICON_global_size; i++ ) {

    if ( all_extents[i,2] == component->global_comp_id ) cycle;

    idx_range[0] = MAX(all_extents[i,0],grid_extent[0]);
    idx_range[1] = MIN[all_extents[i,1],grid_extent[1]);

    if ( idx_range[0] <= idx_range[1] ) n_answers2recv =  n_answers2recv + 1;
  }

  if ( l_debug == 1 ) {
    printf ("Global rank %i :  n_answers2recv %i \n", ICON_global_rank, n_answers2recv);
  }

  if ( n_answers2recv > 0 ) {

    malloc ( source_locs, n_answers2recv * sizeof(source_locs[0]) );
    malloc ( target_locs, n_answers2recv * sizeof(target_locs[0]) );

    /* ----------------------------------
       Initialise values
       ---------------------------------- */

    for ( n = 0; n < n_answers2recv; n++ ) {
      target_locs[n]->source_rank     = -999;
      target_locs[n]->source_list_len = 0;
      target_locs[n]->offset          = 0;
    }

    malloc ( lrequests, n_answers2recv * sizeof(lrequests[0]) );
    malloc ( msg_fm_tgt, msg_len * n_answers2recv * sizeof(msg_fm_tgt[0][0]) );
    malloc ( msg_fm_src, msg_len * n_answers2recv * sizeof(msg_fm_src[0][0]) );

    /* ----------------------------------------------------------------
       Start receiving header messgage 1 from target
       ---------------------------------------------------------------- */

    for ( n = 0; n < n_answers2recv; n++ ) {
      msgtag = initag + 1;
      ierr == MPI_Irecv ( msg_fm_tgt[n][0], msg_len, MPI_INTEGER, MPI_ANY_SOURCE, 
			  msgtag, ICON_comm_active, lrequests[n] );
    }

    n = 0;

    source_rank = -999;

    for ( i = 0; i < ICON_global_size; i++ ) {

      if ( all_extents[i,2] == component->global_comp_id ) cycle;

      idx_range[0] = MAX(all_extents[i,0],grid_extent[0]);
      idx_range[1] = MIN(all_extents[i,1],grid_extent[1]);

      if ( idx_range[0] <= idx_range[1] ) {

	n           = n + 1;
	source_rank = i - 1;

	if ( l_debug == 1 )
	  printf ("Global rank %i : found match with global rank %i \n", ICON_global_rank, source_rank);

	/* ----------------------------------------------------------
	   silly search to determine start and end dimensions
	   ---------------------------------------------------------- */

	for ( ii = 0; ii < len; i++ ) {
	  if ( grid_global_index[ii] < idx_range[0] ) cycle;
	    if ( grid_global_index[ii] >= idx_range[0] ) {
	      idx_range[1] = ii;
	      break;
	    }
	}

	for ( ii = idx_range[0]; ii < len; i++ ) {
	  if ( grid_global_index[ii] > idx_range[1] ) break;
	}

	if ( ii == len ) {
	  idx_range[1] = len-1;
	}
	else {
	  idx_range[1] = ii - 1;
	}

	/* ----------------------------------------------------------
	   Buffered send of list length to the source process 
	   with rank source_rank
	   ---------------------------------------------------------- */
	/*
	   1st) send header messgage 1 to source
	   ---------------------------------------------------------- */

	msg_to_src[0] = idx_range[1] - idx_range[0] + 1;
	msg_to_src[1] = idx_range[0];
	msg_to_src[2] = 999;

	msgtag = initag + 1;

	ierr = psmile_bsend ( msg_to_src, msg_len,
			      MPI_INTEGER, source_rank, msgtag, ICON_comm_active );

	/* ----------------------------------------------------------
	   2nd) send data message 1 to source if list is not empty
	   ---------------------------------------------------------- */

	if ( msg_to_src[0] > 0 ) {
	  msgtag = initag + 2;
	  ierr = psmile_bsend ( grid_global_index(idx_range[1]:idx_range[2]),
				msg_to_src[0], MPI_INTEGER, source_rank, msgtag, ICON_comm_active );
	}
      } // ( idx_range[0] <= idx_range[1] )

    } // ! i = 1, ICON_global_size

  } // ( n_answers2recv > 0 )

  /* -------------------------------------------------------------------
     Receive lists of common index ranges from target processes
     ------------------------------------------------------------------- */

  for ( n = 0; n < n_answers2recv; n++ ) {

    /* ----------------------------------------------------------------
       1st) wait for header message 1 from target
       ---------------------------------------------------------------- */

    ierr = MPI_Waitany ( n_answers2recv, lrequests, index, wstatus );

    tptr = target_locs[index];

    tptr->target_list_len = msg_fm_tgt[index][0];
    tptr->offset          = msg_fm_tgt[index][1];
    tptr->target_rank     = wstatus[MPI_SOURCE];

    malloc ( tptr->target_list, tptr->target_list_len * sizeof(tptr->target_list[0]) );

    /* ----------------------------------------------------------------
       2nd) receive data message 1 from target
       ---------------------------------------------------------------- */

    source_list_len = 0;

    if ( tptr%target_list_len > 0 ) {

      msgtag = wstatus[MPI_TAG] + 1;
      ierr = MPI_Recv ( tptr->target_list, tptr->target_list_len, MPI_INTEGER,
			tptr->target_rank, msgtag, ICON_comm_active, rstatus );

      if ( l_debug == 1 && debug_level > 1 ) {
	for ( i = 0; i < tptr->target_list_len; i++ ) {
	  printf ("Received target list %i %i", i, tptr->target_list[i]);
	}
      }

      /* =====================
	 <<< Beginn ASSERTION
	 ==================== */

      for ( i = 0; i < idx_range[1]; i++ ) {
	if ( grid_global_index[i] > grid_global_index[i+1] ) {
	  printf ("ERROR: Currently ascending order of src list indices is assumed.\n");
	  printf (" %i %i %i \n ", i, grid_global_index[i], grid_global_index[i+1]);
	  ierr = MPI_Abort ( ICON_comm, 1);
	}
      }

      for ( i = 0; i < tptr->target_list_len; i++ ) {
	if ( tptr->target_list[i] > tptr->target_list[i+1] ) {
	  printf ("ERROR: Currently ascending order of src list indices is assumed.\n");
	  printf (" %i %i %i \n ", i, tptr->target_list[i], tptr->target_list[i+1]);
	  ierr = MPI_Abort ( ICON_comm, 1 );
	}
      }

      /* ==================
	 <<< End ASSERTION
	 ================== */

      /* ----------------------------------------------------------------
	 Compare tptr->target_lists with local grid and detect matching indices
	 ---------------------------------------------------------------- */

      i = 0;

      while ( ( grid_global_index[i] < tptr->target_list[0] ) && ( i < len-1 ) ) i = i + 1;

      ii           = 0;
      idx_range[0] = i;
      idx_range[1] = len;

      if ( l_debug == 1 ) 
	printf ("Index range : %i %i\n", idx_range[1], idx_range[2] );

      source_list_len = incr;

      malloc ( srcbuffer, source_list_len * sizeof(srcbuffer[0]) );
      malloc ( tgtbuffer, source_list_len * sizeof(srcbuffer[0]) );

      j = 0;

      /* ---------------------------------------------
	 Try to find the locations of each 
	 target_list element in the grid_global_index
	 --------------------------------------------- */

      location ( tptr->target_list, tptr->target_list_len, 
		 grid_global_index, len, position, found );

      for ( i = idx_range[0]; i < idx_range[1]+1; i++ ) {

	if ( found[i] == 1 ) {

	  /* ---------------------------------
	     Check whether we need more memory
	     --------------------------------- */

	  if ( j + 1 > source_list_len ) {

	    source_list_len = source_list_len + incr;

	    srcbuffer = realloc ( srcbuffer, source_list_len * sizeof(srcbuffer[0]) );
	    tgtbuffer = realloc ( tgtbuffer, source_list_len * sizeof(tgtbuffer[0]) );
	  }

	  j = j + 1;
	  srcbuffer[j] = i;
	  tgtbuffer[j] = position[i];

	  if ( l_debug == 1 && debug_level > 1 )
	    printf (" %i %i <-> %i %i %i \n", i, grid_global_index[i], j, tgtbuffer[j], tptr->target_list_len);
	}

      } // i = idx_range[1], idx_range[2]

      /* ----------------------------------------------------------------
	 Store matching global indices on the source side
	 ---------------------------------------------------------------- */

      source_list_len = j;

    } // tptr%target_list_len > 0

    malloc ( source_locs[index]->source_list, source_list_len * sizeof(source_locs[index]->source_list[0]) );
    malloc ( source_locs[index]->target_list, source_list_len * sizeof[source_locs[index]->target_list[0]) );

    source_locs[index]->target_rank     = tptr->target_rank;
    source_locs[index]->source_list_len = source_list_len;

    /* Convert back to unsorted order */

    for ( i = 0; i < source_list_len + 1; i++ ) {
      source_locs[index]->source_list[i] = grid_global_position[idx[srcbuffer[i]));
      source_locs[index]->target_list[i] = tgtbuffer[i];
    }

    free ( srcbuffer );
    free ( tgtbuffer );

    /* Deallocate target_list as it is not needed anymore */

    free ( tptr->target_list );

    /* ----------------------------------------------------------------
       Send each list back to target
       ---------------------------------------------------------------- */
    /*
      1] first send header with number of entries
      ---------------------------------------------------------------- */

    msg_to_tgt[0] = source_list_len;
    msg_to_tgt[1] = tptr->offset;
    msg_to_tgt[2] = 999;

    msgtag = initag + 2 * ICON_global_size + 1;

    ierr = psmile_bsend ( msg_to_tgt, msg_len, &
			  MPI_INTEGER, tptr->target_rank, msgtag, ICON_comm_active ); 

    if ( l_debug == 1 && debug_level > 1 )
      printf ("Sending back %i to %i with tag %i", msg_len, tptr->target_rank, msgtag);

    /* ----------------------------------------------------------------
       2) send indices for which a match was found
       ---------------------------------------------------------------- */

    if ( source_list_len > 0 ) {
      msgtag = initag  + 2 * ICON_global_size + 2;
      ierr = psmile_bsend ( source_locs[index]->target_list, source_list_len, &
			    MPI_INTEGER, tptr->target_rank, msgtag, ICON_comm_active ); 
    }

  } // ( n = 0; n < n_answers2recv; n++ )

  /* -------------------------------------------------------------------
     Post receive of header messgage from source
     ------------------------------------------------------------------- */

  msgtag = initag + 2 * ICON_global_size + 1;

  for ( n = 0; n < n_answers2recv; n++ ) {

    ierr = MPI_Irecv ( msg_fm_src[n][0], msg_len, MPI_INTEGER,
		       MPI_ANY_SOURCE, msgtag, ICON_comm_active, lrequests[n] );

    if ( l_debug == 1 )
      printf ("Posting receive %i request %i \n", msg_len, lrequests[n]);
  }

  ii = 0;

  for ( n = 0; n < n_answers2recv; n++ ) {

    /* ----------------------------------------------------------------
       Wait for header messages from source
       ---------------------------------------------------------------- */

    ierr = MPI_Waitany ( n_answers2recv, lrequests, index, wstatus );

    /* ----------------------------------------------------------------
       Receive and store lists except empty lists (msg_fm_src[index][1]=0)
       ---------------------------------------------------------------- */

    if ( msg_fm_src[index][0] > 0 ) {

      tptr = target_locs[ii];
      ii = ii + 1;

      tptr->source_list_len = msg_fm_src[index][0];
      tptr->offset          = msg_fm_src[index][1];
      tptr->source_rank     = wstatus[MPI_SOURCE];

      if ( l_debug == 1 ) 
	printf ("Received %i request %i from %i \n", msg_len, lrequests[index], wstatus[MPI_SOURCE]);

      malloc ( tptr->source_list, tptr->source_list_len * sizeof(tptr->source_list) );
      malloc ( tgtbuffer,         tptr->source_list_len * sizeof(tgtbuffer)         );

      msgtag = wstatus[MPI_TAG] + 1;
      ierr =  MPI_Recv ( tgtbuffer, tptr->source_list_len, MPI_INTEGER,
			 tptr->source_rank, msgtag, ICON_comm_active, rstatus );

      /* Add offset on the target side and convert back to original ordering */

      for ( i = 0; i < tptr->source_list_len; i++ ) {
	tptr->source_list[i] = idx[tgtbuffer[i]+tptr->offset-1];
      }

      if ( l_debug == 1 )
	printf ("Offset added: %i \n", tptr->offset - 1 );

      free (tgtbuffer);
    }

  }

  /* -------------------------------------------------------------------
     Check whether we need to provide a restart field
     ------------------------------------------------------------------- */

  // ... to do ...

  /* -------------------------------------------------------------------
     Deallocate memory
     ------------------------------------------------------------------- */

  if ( n_answers2recv > 0 ) {
    free ( lrequests );
    free ( msg_fm_tgt );
    free ( msg_fm_src );
  }

  free ( all_extents );
  free ( grid_global_index );
  free ( grid_global_position );

  free ( idx );
  free ( position );
  free ( found );

#endif
