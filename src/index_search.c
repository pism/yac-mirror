
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "search.h"
#include "dep_list.h"
#include "grid.h"
#include "domain.h"
#include "fields.h"
#include "yacpar.h"

void check_mpi_error(int err, MPI_Comm comm) {

   if (err != MPI_SUCCESS) {

      char err_string[MPI_MAX_ERROR_STRING];
      int err_string_len = MPI_MAX_ERROR_STRING;
      int rank;

      MPI_Error_string(err, err_string, &err_string_len);

      if ( MPI_Comm_rank(comm, &rank) == MPI_SUCCESS)
         printf (  "Error on rank %i %s \n", rank, err_string);
      else
         printf (  "Error on unknown rank %s \n", err_string);
   }
}

/** \file index_search.c
  * \brief Search for integer indices on remote MPI processes
  *
  *  This routine is not yet tested. non-MPI is not yet supported.
 **/

void index_search ( int source_comp_id, int source_grid_id, int location ) {

  struct source * source_locs;
  struct target * target_locs;
  struct target * target_loc;

  struct component * comp;
  struct grid * grid;

  int target_loc_size;
  int source_loc_size;

  int l_debug     = 1;
  int debug_level = 2;

  int nbr_active_grids = 1;
  int nbr_active_comps = 1;

  int i, j, ii, n; // loop indices and counter

  int incr = 256;

  int source_list_len;
  int target_list_len;

  int source_rank;
  int target_rank;
  int *target_list;

  int size;
  int offset;

  int comp_id;
  int grid_id;

  int idx_range[2];

  int n_answers2recv;

  int * msg_fm_tgt;           // header message from target
  int * msg_fm_src;           // header message from source

  int * all_extents;          // grid index entets of all partitions
  int * idx;                  // position of vertex in grid_global_index after sorting
  int * position;             // position of vertex in grid_global_index after sorting
  int * found;                // marker: 1 if position is valid else 0
  int * grid_global_index;    // list of global node indices w/o halo
  int * grid_global_position; // position of vertex in grid_global_index after sorting
  int * global_index_rank;    // rank containing the orinal copy of the inner vertex

  int * srcbuffer;            // temporary buffer
  int * tgtbuffer;            // temporary buffer

  int nbr_local_indices;      // Marker to distinguish internal from halo points

  /* MPI stuff */

  MPI_Status rstatus;
  MPI_Status wstatus;

  MPI_Comm comm;
  MPI_Comm comm_active;       // TODO: Needs to be placed in some .h file and used during index_exchange

  static MPI_Request *lrequests = NULL;
  static MPI_Request lrequest;

  int initag  = 1000;
  int msg_len = 3;

  int grid_extent[msg_len];
  int msg_to_src [msg_len];
  int msg_to_tgt [msg_len];

  int color;
  int key;
  int msgtag;

  int index;

  /* -------------------------------------------------------------------
     Assertion
     ------------------------------------------------------------------- */

  comm = global_comm;

  if ( nbr_active_grids > 1 || nbr_active_comps > 1 ) {
    printf ("More than 1 grid and component per process not yet supported.\n");
    check_mpi_error(MPI_Abort ( comm, 1), comm);
  }

  /* -------------------------------------------------------------------
     Create a communicator which includes only active processes
     This should be moved to another place, e.g. to some end_defininition
     where we do all the preliminary steps to start the real search.
     ------------------------------------------------------------------- */

  key   = 1;
  color = 0;

  if ( nbr_active_comps > 0 && nbr_active_grids > 0 ) color = 1;

  check_mpi_error(MPI_Comm_split ( comm, color, key, &comm_active ), comm);

  grid = unique_id_to_pointer(source_grid_id);
  comp = unique_id_to_pointer(source_comp_id);

  /* -------------------------------------------------------------------
     Important note: From here onwards for the time being we only
     support one local grid and one local component!
     ------------------------------------------------------------------- */

  grid_id = 0;
  comp_id = 0;

  /* Allocate memory and sort global index list that we got from the component.
     First we get rid of the halo points, next we sort the remaining
     values. The original position is kept which is later used for the
     reordering of the results.
  */

  nbr_local_indices = 0;

  size = grid->nbr_indices;

  if ( grid->glob_index_rank != NULL ) {
    for ( i = 0; i < size; i++ ) {
      if ( grid->glob_index_rank[i] == local_rank ) nbr_local_indices = nbr_local_indices + 1;
    }
  }

  /* Subsampling of internal points (w/o halo) */

  if ( nbr_local_indices > 0 ) {

    grid_global_index    = malloc ( nbr_local_indices * sizeof(grid_global_index[0])    );
    grid_global_position = malloc ( nbr_local_indices * sizeof(grid_global_position[0]) );

    ii = 0;

    for ( i = 0; i < size; i++ ) {
      if ( grid->glob_index_rank[i] == local_rank ) {
        grid_global_index[ii]    = grid->grid_glob_index[i];
        grid_global_position[ii] = i;
        ii++;
      }
    }

    size = ii;
  }

  else {

    grid_global_index    = malloc ( size * sizeof(grid_global_index[0]) );
    grid_global_position = malloc ( size * sizeof(grid_global_position[0]) );

    grid_global_index = grid->grid_glob_index;

    nbr_local_indices = size;
  }

  idx      = malloc ( size * sizeof(idx[0])      );
  position = malloc ( size * sizeof(position[0]) );
  found    = malloc ( size * sizeof(position[0]) );

  i = 0;
  while ( i < size ) idx[i] = i++;

  quicksort_index (grid_global_index, size, idx);

  if ( l_debug == 1 && debug_level > 1 ) {
    for ( i = 0; i < size; i++ ) {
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
      grid_extent[1] = grid_global_index[size-1];
      grid_extent[2] = comp->global_comp_id;
      if ( l_debug == 1 ) {
        printf ("extents %i, %i, %i \n", grid_extent[1], grid_extent[2], grid_extent[3] );
      }
    }
  }

  /* ------------------------------------------------------------------- */

  if ( l_debug == 1 )
    printf ( "%i : extent is %i \n", global_rank, grid_extent);

  /* -------------------------------------------------------------------
     Possibly it is wiser to store only target extents on the source
     processes rather that having source extents in all_extents as well.
     ------------------------------------------------------------------- */

  all_extents = malloc ( msg_len * global_size * sizeof(all_extents[0]) );

  check_mpi_error ( MPI_Allgather ( grid_extent, msg_len, MPI_INT,
                                    all_extents, msg_len, MPI_INT,
                                    comm_active ),
                    comm);

  if ( l_debug == 1 && debug_level > 0 ) {
    if ( global_rank == root ) {
      for ( i = 0; i < global_size; i++ ) {
        printf ( "%i : all_extents, %i %i %i \n", i,
        all_extents[i*global_size+0],
        all_extents[i*global_size+1],
        all_extents[i*global_size+2]);
      }
    }
  }

  /* -------------------------------------------------------------------
     Determine range of common extent
     ------------------------------------------------------------------- */

  n_answers2recv = 0;

  for ( i = 0; i < global_size; i++ ) {

    if ( all_extents[i*global_size+2] == comp->global_comp_id ) continue;

    idx_range[0] = MAX(all_extents[i*global_size+0],grid_extent[0]);
    idx_range[1] = MIN(all_extents[i*global_size+1],grid_extent[1]);

    if ( idx_range[0] <= idx_range[1] ) n_answers2recv++;
  }

  if ( l_debug == 1 ) {
    printf ("Global rank %i :  n_answers2recv %i \n", global_rank, n_answers2recv);
  }

  /* ===================================================================
     From here onwards we can distinguish between source and target tasks
     =================================================================== */

  if ( n_answers2recv > 0 ) {

    lrequests  = malloc ( n_answers2recv * sizeof(lrequests[0]) );
    msg_fm_tgt = malloc ( msg_len * n_answers2recv * sizeof(msg_fm_tgt[0]) );
    msg_fm_src = malloc ( msg_len * n_answers2recv * sizeof(msg_fm_src[0]) );

    /* ----------------------------------------------------------------
       Source: start receiving header messgage 1 from target
       ---------------------------------------------------------------- */

    for ( n = 0; n < n_answers2recv; n++ ) {
      msgtag = initag + 1;
      check_mpi_error ( MPI_Irecv ( msg_fm_tgt[n*n_answers2recv+0], msg_len,
                                    MPI_INTEGER, MPI_ANY_SOURCE,
                                    msgtag, comm_active, &lrequest ),
                        comm );
     lrequests[n] = lrequest;
    }

    n = 0;

    source_rank = -999;

    /* ----------------------------------------------------------------
       Target: determine possible intersections with source
       ---------------------------------------------------------------- */

    for ( i = 0; i < global_size; i++ ) {

      if ( all_extents[i,2] == comp->global_comp_id ) continue;

      idx_range[0] = MAX(all_extents[i*global_size+0],grid_extent[0]);
      idx_range[1] = MIN(all_extents[i*global_size+1],grid_extent[1]);

      if ( idx_range[0] <= idx_range[1] ) {

        n++;
        source_rank = i - 1;

        if ( l_debug == 1 )
          printf ("Global rank %i : found match with global rank %i \n", global_rank, source_rank);

        /* ----------------------------------------------------------
           silly search to determine start and end dimensions
           ---------------------------------------------------------- */

        for ( ii = 0; ii < size; i++ ) {
          if ( grid_global_index[ii] < idx_range[0] ) continue;
            if ( grid_global_index[ii] >= idx_range[0] ) {
              idx_range[1] = ii;
              break;
            }
        }

        for ( ii = idx_range[0]; ii < size; i++ ) {
          if ( grid_global_index[ii] > idx_range[1] ) break;
        }

        if ( ii == size )
          idx_range[1] = size-1;
        else
          idx_range[1] = ii - 1;

        /* ----------------------------------------------------------
           Target: buffered send of list length to the source process
           with rank source_rank
           ---------------------------------------------------------- */
        /*
           1st) send header messgage 1 to source
           ---------------------------------------------------------- */

        msg_to_src[0] = idx_range[1] - idx_range[0] + 1;
        msg_to_src[1] = idx_range[0];
        msg_to_src[2] = 999;

        msgtag = initag + 1;

        check_mpi_error ( yac_bsend ( msg_to_src, msg_len,
                                      MPI_INTEGER, source_rank, msgtag,
                                      comm_active ),
                          comm );

        /* ----------------------------------------------------------
           2nd) send data message 1 to source if list is not empty
           ---------------------------------------------------------- */

        if ( msg_to_src[0] > 0 ) {
          msgtag = initag + 2;
          check_mpi_error ( yac_bsend ( grid_global_index[idx_range[1]],
                                        msg_to_src[0], MPI_INTEGER, source_rank,
                                        msgtag, comm_active ),
                            comm );
        }
      } // ( idx_range[0] <= idx_range[1] )

    } // ! i = 1, global_size

  } // ( n_answers2recv > 0 )

  /* -------------------------------------------------------------------
     Source: receive lists of common index ranges from target processes
     ------------------------------------------------------------------- */

  source_locs = malloc ( n_answers2recv * sizeof(source_locs[0]) );
  source_loc_size = n_answers2recv;

  for ( n = 0; n < n_answers2recv; n++ ) {

    /* ----------------------------------------------------------------
       1st) wait for header message 1 from target
       ---------------------------------------------------------------- */

    check_mpi_error(MPI_Waitany ( n_answers2recv, lrequests, &index, &wstatus ), comm);

    target_list_len = msg_fm_tgt[index*n_answers2recv+0];
    offset          = msg_fm_tgt[index*n_answers2recv+1];
    target_rank     = wstatus.MPI_SOURCE;

    target_list = malloc ( target_list_len * sizeof(target_list[0]) );

    /* ----------------------------------------------------------------
       2nd) receive data message 1 from target
       ---------------------------------------------------------------- */

    source_list_len = 0;

    if ( target_list_len > 0 ) {

      msgtag = wstatus.MPI_TAG + 1;
      check_mpi_error ( MPI_Recv ( target_list, target_list_len, MPI_INTEGER,
                                   target_rank, msgtag, comm_active, &rstatus ),
                        comm);

      if ( l_debug == 1 && debug_level > 1 ) {
        for ( i = 0; i < target_list_len; i++ ) {
          printf ("Received target list %i %i", i, target_list[i]);
        }
      }

      /* =====================
         <<< Beginn ASSERTION
         ==================== */

      for ( i = 0; i < idx_range[1]; i++ ) {
        if ( grid_global_index[i] > grid_global_index[i+1] ) {
          printf ("ERROR: Currently ascending order of src list indices is assumed.\n");
          printf (" %i %i %i \n ", i, grid_global_index[i], grid_global_index[i+1]);
          check_mpi_error(MPI_Abort ( comm, 1), comm);
        }
      }

      for ( i = 0; i < target_list_len; i++ ) {
        if ( target_list[i] > target_list[i+1] ) {
          printf ("ERROR: Currently ascending order of src list indices is assumed.\n");
          printf (" %i %i %i \n ", i, target_list[i], target_list[i+1]);
          check_mpi_error(MPI_Abort ( comm, 1 ), comm);
        }
      }

      /* ==================
         <<< End ASSERTION
         ================== */

      /* ----------------------------------------------------------------
         Compare ttarget_lists with local grid and detect matching indices
         ---------------------------------------------------------------- */

      i = 0;

      while ( ( grid_global_index[i] < target_list[0] ) && ( i < size-1 ) ) i++;

      ii           = 0;
      idx_range[0] = i;
      idx_range[1] = size;

      if ( l_debug == 1 )
        printf ("Index range : %i %i\n", idx_range[1], idx_range[2] );

      source_list_len = incr;

      srcbuffer = malloc ( source_list_len * sizeof(srcbuffer[0]) );
      tgtbuffer = malloc ( source_list_len * sizeof(tgtbuffer[0]) );

      j = 0;

      /* ---------------------------------------------
         Try to find the locations of each
         target_list element in the grid_global_index
         --------------------------------------------- */

      location ( target_list, target_list_len,
                 grid_global_index, nbr_local_indices, position, found );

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

          j++;

          srcbuffer[j] = i;
          tgtbuffer[j] = position[i];

          if ( l_debug == 1 && debug_level > 1 )
            printf (" %i %i <-> %i %i %i \n", i, grid_global_index[i], j, tgtbuffer[j], target_list_len);
        }

      } // i = idx_range[1], idx_range[2]

      /* ----------------------------------------------------------------
         Store matching global indices on the source side
         ---------------------------------------------------------------- */

      source_list_len = j;

    } // target_list_len > 0

    source_locs[index].source_list_len = source_list_len;
    source_locs[index].source_list     = malloc ( source_list_len * sizeof(source_locs[index].source_list[0]) );

    source_locs[index].target_rank     = target_rank;

    /* Convert back to unsorted order */

    for ( i = 0; i < source_list_len + 1; i++ ) {
      source_locs[index].source_list[i] = grid_global_position[idx[srcbuffer[i]]];
    }

    /* ----------------------------------------------------------------
       Source: send each list back to target
       ----------------------------------------------------------------

       1st) send header with number of entries
       ---------------------------------------------------------------- */

    msg_to_tgt[0] = source_list_len;
    msg_to_tgt[1] = offset;
    msg_to_tgt[2] = 999;

    msgtag = initag + 2 * global_size + 1;

    check_mpi_error ( yac_bsend ( msg_to_tgt, msg_len,
                                  MPI_INTEGER, target_rank, msgtag,
                                  comm_active ),
                      comm);

    if ( l_debug == 1 && debug_level > 1 )
      printf ("Sending back %i to %i with tag %i", msg_len, target_rank, msgtag);

    /* ----------------------------------------------------------------
       2nd) send indices for which a match was found
       ---------------------------------------------------------------- */

    if ( source_list_len > 0 ) {
      msgtag = initag  + 2 * global_size + 2;
      check_mpi_error ( yac_bsend ( tgtbuffer, source_list_len,
                                    MPI_INTEGER, target_rank, msgtag,
                                    comm_active ),
                        comm);
    }

    free ( srcbuffer );
    free ( tgtbuffer );
    free ( target_list );

  } // ( n = 0; n < n_answers2recv; n++ )

  /* ------------------------------------------------------------------
     Target: get the lists from the source side
     ------------------------------------------------------------------ */

  /* -------------------------------------------------------------------
     1st) post receive of header messgage from source
     ------------------------------------------------------------------- */

  msgtag = initag + 2 * global_size + 1;

  for ( n = 0; n < n_answers2recv; n++ ) {

    check_mpi_error ( MPI_Irecv ( msg_fm_src[n*n_answers2recv+0], msg_len,
                                  MPI_INTEGER, MPI_ANY_SOURCE, msgtag,
                                  comm_active, &lrequest ),
                      comm);

    lrequests[n] = lrequest;

    if ( l_debug == 1 )
      printf ("Posting receive %i request %i \n", msg_len, lrequests[n]);
  }

  ii = 0;

  /* -------------------------------------------------------------------
     2nd) get list if available
     ------------------------------------------------------------------- */

  target_locs = malloc ( n_answers2recv * sizeof(target_locs[0]) );
  target_loc_size = n_answers2recv;

  for ( n = 0; n < n_answers2recv; n++ ) {
    target_locs[n].source_list_len = 0;
    target_locs[n].offset          = 0;
    target_locs[n].source_rank     = -999;
  }

  for ( n = 0; n < n_answers2recv; n++ ) {

    check_mpi_error ( MPI_Waitany ( n_answers2recv, lrequests, &index, &wstatus ),
                      comm);

    /* ----------------------------------------------------------------
       Receive and store lists except empty lists (msg_fm_src[index*n_answers2recv+1]=0)
       ---------------------------------------------------------------- */

    if ( msg_fm_src[index*n_answers2recv+0] > 0 ) {

      target_loc = &target_locs[ii];
      ii++;

      target_loc->source_list_len = msg_fm_src[index*n_answers2recv+0];
      target_loc->offset          = msg_fm_src[index*n_answers2recv+1];
      target_loc->source_rank     = wstatus.MPI_SOURCE;

      if ( l_debug == 1 )
        printf ("Received %i request %i from %i \n", msg_len, lrequests[index], wstatus.MPI_SOURCE);

      target_loc->source_list = malloc ( target_loc->source_list_len * sizeof(target_loc->source_list[0]) );
      tgtbuffer               = malloc ( target_loc->source_list_len * sizeof(tgtbuffer[0]) );

      msgtag = wstatus.MPI_TAG + 1;
      check_mpi_error ( MPI_Recv ( tgtbuffer, target_loc->source_list_len,
                                   MPI_INT, target_loc->source_rank, msgtag,
                                   comm_active, &rstatus ),
                        comm );

      /* Add offset on the target side and convert back to original ordering */

      for ( i = 0; i < target_loc->source_list_len; i++ ) {
        target_loc->source_list[i] = idx[tgtbuffer[i]+target_loc->offset-1];
      }

      if ( l_debug == 1 )
        printf ("Offset added: %i \n", target_loc->offset - 1 );

      free (tgtbuffer);
    }

  }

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

}
