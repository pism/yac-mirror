/**
 * @file interpolation_method_patch_smooth.c
 *
 * \brief implementation of the patch recovery interpolation
 *
 * \section interpolation_method_patch_smooth Communication schema for patch recovery
 *
 * Prerequisite for this algorithm is the availability of a list of target
 * cells with its associated overlapping source cell on the local rank
 * plus information about ranks which may contain additional source cell
 * overlapping the target.
 *
 * Intersection cells between source and target cells are determined.
 *
 * The source processes exchange information, and for each target cell
 * a master is identified, which collects the patch_cells from other source
 * ranks where an overlap with the particular target cell was detected.
 * Information is sent back from the master ranks to the servant ranks,
 * whether target cells can be processed or not. Target cells that can be
 * handled by the master ranks are eliminated on the server ranks, and the
 * next interpolation method is called.
 *
 *  \msc
 *    width = "800";
 *    "Master Sources","Servant Sources";
 *    |||;
 *    "Master Sources" box "Servant Sources" [label="build target and overlapping source cells",
 *                       URL="\ref do_search_interpolation_method_patch_smooth"];
 *    |||;
 *    "Master Sources" box "Servant Sources" [label="construct source and target cells"];
 *    "Master Sources" box "Servant Sources" [label="exclude source cells that are located in halos"];
 *    "Master Sources" box "Servant Sources" [label="calculate weights for patch recovery method"];
 *    "Master Sources" box "Servant Sources" [label="identify master and servant ranks"];
 *    "Master Sources" box "Servant Sources" [label="determine send and receive information"];
 *    "Servant Sources" box "Servant Sources" [label="post receive_callback_accepted for answer from master ranks"];
 *    "Master Sources"<-"Servant Sources" [label="patch cell and provenance data"];
 *    "Master Sources" box "Master Sources" [label="post receive_callback_patch_smooth_cells for patch cells and provenance data"];
 *    "Servant Sources" box "Servant Sources" [label="post 2nd set of callback receive message"];
 *    |||;
 *    "Master Sources" box "Servant Sources" [label="continue with second part",
 *                       URL="\ref do_search_interpolation_method_patch_smooth_continue"];
 *    |||;
 *    "Master Sources" box "Master Sources" [label="check if target cell is fully covered"];
 *    "Master Sources"->"Servant Sources" [label="list of cells that can be processed by the master"];
 *    "Master Sources" box "Servant Sources" [label="reorder weights according to increasing global cell ID"];
 *    "Servant Sources" box "Servant Sources" [label="erase target cells from local list"];
 *    |||;
 *  \endmsc
 *
 */
/*
 * Keywords:
 * Maintainer: Rene Redler <rene.redler@mpimet.mpg.de>
 * URL: https://doc.redmine.dkrz.de/YAC/html/index.html
 *
 * This file is part of YAC.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are  permitted provided that the following conditions are
 * met:
 *
 * Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
 *
 * Redistributions in binary form must reproduce the above copyright
 * notice, this list of conditions and the following disclaimer in the
 * documentation and/or other materials provided with the distribution.
 *
 * Neither the name of the DKRZ GmbH nor the names of its contributors
 * may be used to endorse or promote products derived from this software
 * without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS
 * IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
 * TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
 * PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER
 * OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>
#include <assert.h>
#include <stdint.h>

#include "grid.h"
#include "interpolation_method.h"
#include "interpolation_method_patch_smooth.h"
#include "interpolation_plan.h"
#include "clipping.h"
#include "search.h"
#include "global_search.h"
#include "ensure_array_size.h"
#include "utils.h"
#include "patch_recovery.h"

// -----------------------------------------------------------------------------

static void
do_search_interpolation_method_patch_smooth ( struct interpolation_method ** method,
                                       struct interpolation_plan_element ** plan_stack,
                                       int * global_ids, double (*coordinates_xyz)[3],
                                       enum yac_location tgt_location,
                                       unsigned num_cells,
                                       unsigned * num_interpolated_cells,
                                       struct interpolation_method_data_request ** data_request );

static void
enddef_interpolation_method_patch_smooth ( struct interpolation_method ** method );

static void
get_source_exchange_data_interpolation_method_patch_smooth ( struct interpolation_method ** method,
                                                      struct interpolation_method_data_request *** data_request );

static void
delete_interpolation_method_patch_smooth ( struct interpolation_method * method );

static struct global_search *
get_global_search ( struct interpolation_method * method );

static void
set_finish_callback ( struct interpolation_method * method,
                      void (*callback)(void * user_data),
                      void * user_data);

// -----------------------------------------------------------------------------

static struct interpolation_method_vtable
interpolation_method_patch_smooth_vtable = {do_search_interpolation_method_patch_smooth,
                                     enddef_interpolation_method_patch_smooth,
                                     get_source_exchange_data_interpolation_method_patch_smooth,
                                     delete_interpolation_method_patch_smooth,
                                     get_global_search,
                                     set_finish_callback};

struct interpolation_method_patch_smooth_tags {
  unsigned header1_exchange;
  unsigned header2_exchange;
  unsigned global_id_exchange;
  unsigned patch_cells_exchange;
  unsigned accepts_exchange;
};

struct interpolation_method_patch_smooth {
  struct interpolation_method_vtable * vtable;
  void (*finish_callback)(void * user_data);
  void * finish_user_data;
  struct global_search * search;
  struct domain * domain;
  struct points *** points;
  struct mask *** masks;
  unsigned num_pointsets;
  int polynom_order;
  int gauss_order;
  double corner_weight;
  unsigned extend_source_patch_smooth;
  unsigned allow_extrapolation;
  unsigned use_source_mask;
  unsigned points_idx;
  struct interpolation_method_data_request ** data_request;
  struct interpolation_method_patch_smooth_tags tags;
};

//! contains information on a single overlap between a source and a target cell
struct overlap {
  int subdomain_id;             //!< global source cell subdomain ID
  int global_cell_id;           //!< global source cell ID
  int local_cell_id;            //!< local source cell ID
  int rank;                     //!< source cell rank
  struct grid_cell SourceCell;  //!< complete source cell info
};

//! contains all information that is relevant for the interpolation of a single
//! target cell
struct weight_provenance {
  int target_cell_id;           //!< id of the target cell
  unsigned master_rank;         //!< rank of the source process that is
                                //!< responsible for interpolating this
                                //!< target cell
  unsigned num_other_src_ranks; //!< number of source processes (not including
                                //!< the master) that have cells, which have
                                //!< an overlap with the target cell (this is
                                //!< only available on the respective master)
  unsigned * servant_ranks;     //!< ranks of source processes (not including
                                //!< the master) that have cells, which have
                                //!< an overlap with the target cell (this is
                                //!< only available on the respective master)
  unsigned num_overlaps;        //!< total number of overlaps
  struct overlap * overlaps;    //!< array containing information on all
                                //!< overlaps
  double * weight;              //!< source cell partial weights
  int cell_can_be_interpolated; //!< flag that indicates whether the target
                                //!< cell can be interpolated

  struct grid_cell TargetCell;  //!< additional info about the target cell:
                                //!< corner coordinates, number of corners
};

struct send_buffer {
  unsigned num_target_cells;        //!< number of target cells to be sent
  size_t buffer_array_size;         //!< size of buffer
  size_t buffer_size;               //!< size of buffer
  int position;                     //!< position of packed buffer
  int * ibuffer;                    //!< int buffer
  char * cbuffer;                   //!< buffer for packing
                                    //!< - source cell ids, its owners and number of vertices
                                    //!< - source cell edge types
                                    //!< - source cell coordinates
                                    //!< - target cell IDs
                                    //!< - number of source cells
};

struct local_point {
  int global_cell_id;
  unsigned tgt_cell_idx;
  unsigned overlap_idx;
};

struct temp_recv_patch_smooth_cells {

  struct search_data_patch_smooth * data;
  unsigned num_target_cells;
};

// -----------------------------------------------------------------------------

static void
recv_callback_patch_smooth_cells ( struct communicator * comm,
                            struct comm_message message,
                            void * user_data );

static void
recv_callback_accepts ( struct communicator * comm, struct comm_message message,
                        void * user_data );

// -----------------------------------------------------------------------------

static void
generate_tag_string ( char * buf, size_t buffer_size,
                      char const * tag_base_str,
                      char const * source_domain_name,
                      char const * target_domain_name,
                      char const * stack_name,
                      int points_idx,
                      int unique_interpolation_method_id,
                      int polynom_order,
                      int gauss_order,
                      double corner_weight,
                      unsigned extend_source_patch_smooth,
                      unsigned allow_extrapolation,
                      unsigned use_source_mask,
                      char const * tag_str) {

  int ret_val;
  ret_val = snprintf ( buf, buffer_size, "%s%s%s%s%d%d%d%d%f%u%u%u%s", tag_base_str,
                       source_domain_name, target_domain_name, stack_name,
                       points_idx, unique_interpolation_method_id,
                       polynom_order, gauss_order, corner_weight, extend_source_patch_smooth,
                       allow_extrapolation, use_source_mask, tag_str );

  if ( ret_val < 0 || (size_t)ret_val >= buffer_size )
    yac_internal_abort_message ( "ERROR(generate_tag_string): truncation", __FILE__, __LINE__ );
}

// -----------------------------------------------------------------------------

static void
generate_interpolation_method_patch_smooth_tag ( struct interpolation_method_patch_smooth * method,
                                          char const * stack_name ) {

  char const * str_base_str                    = "interpolation method patch smooth";
  char const * str_generator_string            = "generator string";
  char const * str_header1_exchange            = "header1 exchange";
  char const * str_header2_exchange            = "header2 exchange";
  char const * str_global_id_exchange          = "global id exchange";
  char const * str_patch_smooth_cells_exchange = "patch_cells exchange";
  char const * str_accepts_exchange            = "accepts exchange";

  struct global_search * search;

  search = get_global_search((struct interpolation_method *)method);

  struct communicator * comm;

  comm = yac_get_domain_comm(yac_get_local_domain(search));

  char const * source_domain_name;
  char const * target_domain_name;

  source_domain_name = yac_get_local_domain_name(search);
  target_domain_name = yac_get_remote_domain_name(search);

  unsigned max_tag_strlen = strlen(str_global_id_exchange);

  unsigned max_str_buf_size = max_tag_strlen;
  max_str_buf_size += strlen(str_base_str);
  max_str_buf_size += strlen(source_domain_name);
  max_str_buf_size += strlen(target_domain_name);
  max_str_buf_size += strlen(stack_name) + 10      // for points_idx
                                         + 10      // for unique_method_id
                                         + 20      // for polynom and gauss order
                                         + 20      // for extend and extrapolation
                                         + 10      // for use of source mask
                                         +  1;     // for '\0'

   char * unique_generator_string = xmalloc(max_str_buf_size);
   generate_tag_string ( unique_generator_string, max_str_buf_size, str_base_str, source_domain_name,
                         target_domain_name, stack_name, method->points_idx,
                         yac_get_unique_id_interpolation_method((struct interpolation_method *)method),
                         method->polynom_order, method->gauss_order, method->corner_weight,
                         method->allow_extrapolation, method->extend_source_patch_smooth,
                         method->use_source_mask,
                         str_generator_string );

   char * tag_strings[5];
   tag_strings[0] = xmalloc(max_str_buf_size);
   generate_tag_string ( tag_strings[0], max_str_buf_size, str_base_str, source_domain_name,
                         target_domain_name, stack_name, method->points_idx,
                         yac_get_unique_id_interpolation_method((struct interpolation_method *)method),
                         method->polynom_order, method->gauss_order, method->corner_weight,
                         method->allow_extrapolation, method->extend_source_patch_smooth,
                         method->use_source_mask,
                         str_header1_exchange );


   tag_strings[1] = xmalloc(max_str_buf_size);
   generate_tag_string ( tag_strings[1], max_str_buf_size, str_base_str, source_domain_name,
                         target_domain_name, stack_name, method->points_idx,
                         yac_get_unique_id_interpolation_method((struct interpolation_method *)method),
                         method->polynom_order, method->gauss_order, method->corner_weight,
                         method->allow_extrapolation, method->extend_source_patch_smooth,
                         method->use_source_mask,
                         str_header2_exchange );


   tag_strings[2] = xmalloc(max_str_buf_size);
   generate_tag_string ( tag_strings[2], max_str_buf_size, str_base_str, source_domain_name,
                         target_domain_name, stack_name, method->points_idx,
                         yac_get_unique_id_interpolation_method((struct interpolation_method *)method),
                         method->polynom_order, method->gauss_order, method->corner_weight,
                         method->allow_extrapolation, method->extend_source_patch_smooth,
                         method->use_source_mask,
                         str_global_id_exchange );


   tag_strings[3] = xmalloc(max_str_buf_size);
   generate_tag_string ( tag_strings[3], max_str_buf_size, str_base_str, source_domain_name,
                         target_domain_name, stack_name, method->points_idx,
                         yac_get_unique_id_interpolation_method((struct interpolation_method *)method),
                         method->polynom_order, method->gauss_order, method->corner_weight,
                         method->allow_extrapolation, method->extend_source_patch_smooth,
                         method->use_source_mask,
                         str_patch_smooth_cells_exchange );


   tag_strings[4] = xmalloc(max_str_buf_size);
   generate_tag_string ( tag_strings[4], max_str_buf_size, str_base_str, source_domain_name,
                         target_domain_name, stack_name, method->points_idx,
                         yac_get_unique_id_interpolation_method((struct interpolation_method *)method),
                         method->polynom_order, method->gauss_order, method->corner_weight,
                         method->allow_extrapolation, method->extend_source_patch_smooth,
                         method->use_source_mask,
                         str_accepts_exchange );

   unsigned tags[5];

   yac_get_unique_comm_tags(
      comm, unique_generator_string, (char const **)tag_strings, 5, tags);

   free(unique_generator_string);

   method->tags.header1_exchange = tags[0];
   method->tags.header2_exchange = tags[1];
   method->tags.global_id_exchange = tags[2];
   method->tags.patch_cells_exchange = tags[3];
   method->tags.accepts_exchange = tags[4];

   for (unsigned i = 0; i < 5; ++i) free(tag_strings[i]);
}

// -----------------------------------------------------------------------------

struct interpolation_method *
yac_new_interpolation_method_patch_smooth_mask ( struct global_search * search,
                                          struct domain * domain,
                                          char const * stack_name,
                                          struct points *** points,
                                          struct mask *** masks,
                                          unsigned num_pointsets,
                                          unsigned polynom_order,
                                          unsigned gauss_order,
                                          double corner_weight,
                                          unsigned extend_source_patch_smooth,
                                          unsigned allow_extrapolation,
                                          unsigned points_idx,
                                          unsigned use_source_mask ) {

   // ensure that the right point data is available

   if (num_pointsets == 0)
      yac_internal_abort_message ("ERROR(new_interpolation_method_patch_smooth_mask): missing "
                                  "data points.", __FILE__, __LINE__);

   if (points_idx >= num_pointsets)
      yac_internal_abort_message ("ERROR(new_interpolation_method_patch_smooth_mask): invalid "
                                  "points_idx.", __FILE__, __LINE__);

   if (points == NULL || points[0] == NULL || points[0][points_idx] == NULL)
      yac_internal_abort_message ("ERROR(new_interpolation_method_patch_smooth_mask): no point set "
                                  "data available", __FILE__, __LINE__);
   if (points[0][points_idx]->location != CELL)
      yac_internal_abort_message ("ERROR(new_interpolation_method_patch_smooth_mask): data points "
                                  "have wrong location type (needs to be CELL).",
                                  __FILE__, __LINE__);

  struct interpolation_method_patch_smooth * method;

  method = xmalloc(1 * sizeof(*method));

  method->vtable = &interpolation_method_patch_smooth_vtable;
  method->search = search;
  method->finish_callback = NULL;
  method->finish_user_data = NULL;
  method->use_source_mask = use_source_mask;
  method->points_idx = points_idx;
  method->polynom_order = polynom_order;
  method->gauss_order = gauss_order;
  method->corner_weight = corner_weight;
  method->extend_source_patch_smooth = extend_source_patch_smooth;
  method->allow_extrapolation = allow_extrapolation;
  method->domain = domain;
  method->points = points;
  method->masks = masks;
  method->num_pointsets = num_pointsets;

  yac_init_interpolation_method((struct interpolation_method *)method, search);

  generate_interpolation_method_patch_smooth_tag(method, stack_name);

  return (struct interpolation_method *)method;
}

// -----------------------------------------------------------------------------

struct interpolation_method *
yac_new_interpolation_method_patch_smooth ( struct global_search * search,
                                     struct domain * domain,
                                     char const * stack_name,
                                     struct points *** points,
                                     struct mask *** masks,
                                     unsigned num_pointsets,
                                     unsigned polynom_order,
                                     unsigned gauss_order,
                                     double corner_weight,
                                     unsigned extend_source_patch_smooth,
                                     unsigned allow_extrapolation,
                                     unsigned points_idx ) {

   unsigned use_source_mask = 1;

   return yac_new_interpolation_method_patch_smooth_mask ( search, domain, stack_name, points,
                                                    masks, num_pointsets,
                                                    polynom_order, gauss_order, corner_weight,
                                                    extend_source_patch_smooth, allow_extrapolation,
                                                    points_idx, use_source_mask );
}

// -----------------------------------------------------------------------------

static int
index_location_patch_smooth ( unsigned len, int * list, int list_req ) {

   //
   // simple bisection algorithm, list must be ordered.
   // -------------------------------------------------

   int j1, j2, j3;

   // Initialize lower and upper limits

   int location = -1;

   j1 = 0;

   j3 = len;

   while ( (j3-j1) > 0 ) {

      // Compute midpoint

      j2 = (j3+j1)/2;

      // replace lower or upper limit

      if ( (list[len-1] > list[0]) == (list_req > list[j2]) )
         j1 = j2;
      else
         j3 = j2;

      if ( list_req == list[j2] ) {
         location = j2;
         break;
      }
   }
   return location;
}

static int index_location_patch_smooth_uint(
   size_t len, unsigned * list, unsigned list_req) {

   //
   // simple bisection algorithm, list must be ordered.
   // -------------------------------------------------

   int j1, j2, j3;

   // Initialize lower and upper limits

   int location = -1;

   j1 = 0;

   j3 = (int)len;

   while ( (j3-j1) > 0 ) {

      // Compute midpoint

      j2 = (j3+j1)/2;

      // replace lower or upper limit

      if ( (list[len-1] > list[0]) == (list_req > list[j2]) )
         j1 = j2;
      else
         j3 = j2;

      if ( list_req == list[j2] ) {
         location = j2;
         break;
      }
   }
   return location;
}

// -----------------------------------------------------------------------------

static void
insertion_sort_uint ( unsigned element, unsigned * a, size_t * curr_length ) {

   size_t i, j;

   if (*curr_length > 0) {

      for (i = 0; i < *curr_length; ++i)
         if (a[i] >= element) break;

      // if the element is already in the array
      if ((i != *curr_length) && (a[i] == element)) return;

      // copy new element into array and move bigger elements one position up
      for (j = *curr_length; j > i; --j) {

         a[j] = a[j-1];
      }

      a[i] = element;

      // increase array length indicator
      ++(*curr_length);

   } else {

      a[0] = element;
      *curr_length = 1;

   }
}

// -----------------------------------------------------------------------------

/** remove duplicated temporary overlap entries and those
 *  which have been marked as local_id = -1
 *
 */
static void
remove_overlaps ( struct overlap *overlaps, unsigned *num_overlaps ) {

   unsigned i;
   unsigned nSourceCells = *num_overlaps;
   unsigned new_num_overlaps = 0;

   if ( nSourceCells == 0 ) return;

   // remove overlaps with local_id == -1

   for (i = 0; i < nSourceCells; ++i) {
      if ( overlaps[i].local_cell_id != -1) {
         if (i != new_num_overlaps) {
            yac_free_grid_cell(&(overlaps[new_num_overlaps].SourceCell));
            overlaps[new_num_overlaps] = overlaps[i];
            yac_init_grid_cell(&(overlaps[i].SourceCell));
         }
         new_num_overlaps++;
      }
   }

   for (i = new_num_overlaps; i < nSourceCells; ++i)
    yac_free_grid_cell(&(overlaps[i].SourceCell));

   *num_overlaps = new_num_overlaps;
}

// -----------------------------------------------------------------------------

/** reorders the arrays global_ids and coordinates_xyz such
 * that the cells specified in the put_to_front array are at the
 * beginning of the three arrays
 */

static void
reorder_cells ( int * global_ids, double (*coordinates_xyz)[3],
      struct weight_provenance * weight_provenance,
      unsigned num_cells_to_front ) {

   for (unsigned i = 0; i < num_cells_to_front; ++i) {

      if ( !weight_provenance[i].cell_can_be_interpolated ) {

         // find a cell to replace the current one
         unsigned j;
         for (j = i + 1; !weight_provenance[j].cell_can_be_interpolated; ++j);

         int temp_id;
         struct weight_provenance temp_weight_provenance;

         double temp_coord[3] = {coordinates_xyz[i][0],
                                 coordinates_xyz[i][1],
                                 coordinates_xyz[i][2]};
         coordinates_xyz[i][0] = coordinates_xyz[j][0];
         coordinates_xyz[i][1] = coordinates_xyz[j][1];
         coordinates_xyz[i][2] = coordinates_xyz[j][2];
         coordinates_xyz[i][0] = temp_coord[0];
         coordinates_xyz[i][1] = temp_coord[1];
         coordinates_xyz[i][2] = temp_coord[2];

         temp_id = global_ids[i], global_ids[i] = global_ids[j], global_ids[j] = temp_id;
         temp_weight_provenance = weight_provenance[i];
         weight_provenance[i]   = weight_provenance[j];
         weight_provenance[j]   = temp_weight_provenance;
      }
   }
}

// -----------------------------------------------------------------------------

struct search_data_patch_smooth {

  struct interpolation_method ** method_stack;
  struct interpolation_plan_element ** plan_stack;

  int * global_ids;                               //!< global ids of target cells that are to be
                                                  //!< interpolated by the local process
  double (*coordinates_xyz)[3];                   //!< cartesian (centre) coordinates of the target cells
  enum yac_location tgt_location;                 //!< location of the target points
  unsigned num_cells;                             //!< number of target cells
  unsigned * num_interpolated_cells;              //!< number of cells that are interpolated by
                                                  //!< the patch_recovery remapping interpolation method (this is
                                                  //!< determined in \ref do_search_interpolation_method_patch_smooth_continue
                                                  //!< ( \ref remove_cells ))
  unsigned num_patch_smooth_cells_messages_to_receive; //!< number of open message for source cell exchange
  unsigned num_accepts_messages_to_receive;       //!< number of open message for rejected target cells

  struct weight_provenance * weight_provenance;   //!< patch cells, weights and metadata calculated based on intersections

  int * target_cell_ids_to_remove;                //!< array containing all global target cell ids of cells that have to be removed
  int num_target_cell_ids_to_remove;              //!< number of ids in target_cell_ids_to_remove
};

// -----------------------------------------------------------------------------

static void
get_num_sampling_points ( struct weight_provenance weight_provenance,
                          unsigned num_gauss_points,
                          unsigned *num_sampling_points,
                          unsigned *num_cells,
                          unsigned *num_polygons ) {

   unsigned i;
   unsigned num_source_cells = weight_provenance.num_overlaps;

   *num_cells           = 0;
   *num_polygons        = 0;
   *num_sampling_points = 0;

   for ( i = 0; i < num_source_cells; ++i ) {
      if ( weight_provenance.overlaps[i].SourceCell.num_corners == 3 ) {
         *num_sampling_points += num_gauss_points;
         *num_cells = *num_cells+1;
      }
      else {
         *num_sampling_points +=
            (unsigned)(weight_provenance.overlaps[i].SourceCell.num_corners) *
            num_gauss_points;
         *num_polygons = *num_polygons + 1;
      }
   }
}

// -----------------------------------------------------------------------------

/**
 * Removes cells from the list of target cells (even if they could
 * be interpolated by the local process). This is because they are going
 * to be interpolated by another source process which might later
 * request some data from the local process to do the interpolation.
 *
 * @param[in] num_cells_to_be_removed  number of cells that are interpolated
 *                                     by another source process
 * @param[in] global_ids_to_be_removed array with global ids of target cells
 *                                     that are to be removed from the local list
 * @param[in] data                     basic search data (see \ref search_data_patch_smooth)
 */
static void
remove_cells ( unsigned num_cells_to_be_removed, int * global_ids_to_be_removed,
      struct search_data_patch_smooth * data ) {

   if (num_cells_to_be_removed > 0) {

      unsigned new_num_cells = data->num_cells;
      int * remaining_cells;
      yac_remove_points(data->global_ids, &new_num_cells,
                        global_ids_to_be_removed, num_cells_to_be_removed,
                        &remaining_cells);

      // remove cells, which are interpolated by other source processes
      int idx = (new_num_cells > 0)?(remaining_cells[0]):(-1);
      for (unsigned i = 0, j = 0; i < data->num_cells; ++i) {

         // if the current cell is not to be removed
         if (i == idx) {

            // if no cells have been removed yet -> the order in the arrays global_ids
            // coordinates_xyz is still correct to this point
            if (i != j) {

               data->weight_provenance[j] = data->weight_provenance[i];
               data->coordinates_xyz[j][0] = data->coordinates_xyz[i][0];
               data->coordinates_xyz[j][1] = data->coordinates_xyz[i][1];
               data->coordinates_xyz[j][2] = data->coordinates_xyz[i][2];
            }

            if (j < new_num_cells - 1) idx = remaining_cells[++j];

         } else {

            // if a cell is to be removed

            for (unsigned k = 0; k < data->weight_provenance[i].num_overlaps;
                 ++k)
              yac_free_grid_cell(
                &(data->weight_provenance[i].overlaps[k].SourceCell));

            data->weight_provenance[i].num_overlaps = 0;

            if (data->weight_provenance[i].overlaps != NULL)
              free(data->weight_provenance[i].overlaps);
            if (data->weight_provenance[i].weight != NULL)
              free(data->weight_provenance[i].weight);
            if (data->weight_provenance[i].servant_ranks != NULL)
              free(data->weight_provenance[i].servant_ranks);
            yac_free_grid_cell(&data->weight_provenance[i].TargetCell);
         }
      }
      free(remaining_cells);
      data->num_cells = new_num_cells;
   }
}

// -----------------------------------------------------------------------------

/**
 * Check for source cells that are required for the interpolation, which are located on
 * other source processes or on another local subdomain (which the target cell is
 * not assigned to).
 *
 * @param[out] num_remote_cells  number of cells in remote_cells
 * @param[out] remote_cells      global ids of source cells, required for
 *                               the interpolation, that are located on
 *                               remote source domains
 * @param[out] remote_cell_ranks rank for process that has the respective
 *                               remote cell
 * @param[in]  data              basic search data (see \ref search_data_patch_smooth)
 */
static void
check_for_remote_cells ( unsigned * num_remote_cells,
                         int ** remote_cells,
                         int ** remote_cell_ranks,
                         struct search_data_patch_smooth * data ) {

  struct interpolation_method_patch_smooth * method_patch_smooth;
  method_patch_smooth = (struct interpolation_method_patch_smooth*)(data->method_stack[0]);
  struct communicator * comm = yac_get_domain_comm(yac_get_local_domain(method_patch_smooth->search));
  int comm_rank = yac_get_comm_rank(comm);

  unsigned i, j, k;
  size_t remote_cells_size = 0;
  size_t remote_cell_ranks_size = 0;

  struct weight_provenance * weight_provenance = data->weight_provenance;

  *num_remote_cells = 0;
  *remote_cells = NULL;
  *remote_cell_ranks = NULL;

  for ( i = 0; i < *(data->num_interpolated_cells); ++i ) {

     for  ( k = 0; k < weight_provenance[i].num_overlaps; ++k ) {

        if ( weight_provenance[i].overlaps[k].rank != comm_rank) {

           // avoid double entries
           for (j = 0; j < *num_remote_cells; ++j)
              if ((*remote_cells)[j] == weight_provenance[i].overlaps[k].global_cell_id)
                 break;

           if ((j != *num_remote_cells) && (*num_remote_cells > 0)) continue;

           // remote cells
           *num_remote_cells = *num_remote_cells + 1;

           ENSURE_ARRAY_SIZE(*remote_cells, remote_cells_size,
                 *num_remote_cells);

           ENSURE_ARRAY_SIZE(*remote_cell_ranks, remote_cell_ranks_size,
                 *num_remote_cells);

           (*remote_cells)[*num_remote_cells-1] = weight_provenance[i].overlaps[k].global_cell_id;
           (*remote_cell_ranks)[*num_remote_cells-1] = weight_provenance[i].overlaps[k].rank;

        }
     }
  }

  yac_quicksort_index(
    *remote_cells, (size_t)(*num_remote_cells), *remote_cell_ranks);
}

// -----------------------------------------------------------------------------

/**
 * generates the interpolation_plan_element based on the collected search data
 *
 * @param[in]  data                             basic search data (see \ref search_data_patch_smooth)
 * @param[in]  remote_cells                     global ids of source cells, required for
 *                                              the interpolation, that are located on
 *                                              remote source domains
 * @param[in]  num_remote_cells                 number of remote cells listed in
 *                                              remote_cells
 */

static struct interpolation_plan_element *
generate_interpolation_plan_patch_smooth ( struct search_data_patch_smooth * data,
                                    int * remote_cells,
                                    unsigned num_remote_cells ) {

  if (*(data->num_interpolated_cells) == 0) return NULL;

  struct weight_provenance *weight_provenance;
  struct interpolation_method_patch_smooth * method_patch_smooth;
  unsigned points_idx;

  weight_provenance = data->weight_provenance;
  method_patch_smooth = (struct interpolation_method_patch_smooth*)(data->method_stack[0]);
  points_idx = method_patch_smooth->points_idx;

  unsigned i, j, n;

  unsigned * src_indices;
  unsigned * num_src_per_tgt;
  double * weights;
  unsigned num_src_indices;

  num_src_per_tgt = xmalloc(*(data->num_interpolated_cells) * sizeof(*num_src_per_tgt));

  unsigned num_total_weights = 0;

  struct communicator * comm = yac_get_domain_comm(yac_get_local_domain(method_patch_smooth->search));
  int comm_rank = yac_get_comm_rank(comm);

  for (n = 0; n < *(data->num_interpolated_cells); ++n ) {
     num_src_per_tgt[n] = weight_provenance[n].num_overlaps;
     num_total_weights += weight_provenance[n].num_overlaps;
  }

  // store weights in a single stream
  weights = xmalloc(num_total_weights * sizeof(*weights));
  src_indices = xmalloc(3 * num_total_weights * sizeof(*src_indices));

  j = 0;
  for (n = 0; n < *(data->num_interpolated_cells); ++n ) {
     for ( i = 0; i < weight_provenance[n].num_overlaps; ++i ) {
        weights[j] = weight_provenance[n].weight[i];
        ++j;
     }
  }

  // loop over all target cells that can be interpolated by this process

  for ( n = 0, num_src_indices = 0; n < *(data->num_interpolated_cells); ++n ) {

     // store requests to other source processes if necessary
     for ( i = 0; i < weight_provenance[n].num_overlaps; ++i ) {

        if ( weight_provenance[n].overlaps[i].rank != comm_rank ) {

           // source cell weights come from a remote rank

           int index =
              index_location_patch_smooth(
                 num_remote_cells, remote_cells,
                 weight_provenance[n].overlaps[i].global_cell_id);

           if (index == -1)
              yac_internal_abort_message("ERROR: could not find source point in remote data\n",
                                         __FILE__, __LINE__);

           src_indices[3*num_src_indices+0] = 0;
           src_indices[3*num_src_indices+1] = points_idx;
           src_indices[3*num_src_indices+2] = index;

        } else {

           // we have the source cell data in our own subdomain
           src_indices[3*num_src_indices+0] = weight_provenance[n].overlaps[i].subdomain_id + 1;
           src_indices[3*num_src_indices+1] = points_idx;
           src_indices[3*num_src_indices+2] = weight_provenance[n].overlaps[i].local_cell_id;
        }

        num_src_indices++;
     }
  }

  unsigned num_pointsets = method_patch_smooth->num_pointsets;

  unsigned * num_remote_cells_;

  num_remote_cells_ = xcalloc(num_pointsets, sizeof(*num_remote_cells_));
  num_remote_cells_[points_idx] = num_remote_cells;

  // generate a plan to execute the interpolation
  struct interpolation_plan_element * plan;

  plan = xmalloc(1 * sizeof(*plan));

  // construct interpolation plan as a weighted sum of points
  yac_init_interpolation_plan_element_wpointsum ( plan, *(data->num_interpolated_cells),
                                                  src_indices, num_src_per_tgt, weights,
                                                  num_remote_cells_, num_pointsets );
  free(num_remote_cells_);
  free(num_src_per_tgt);
  free(src_indices);
  free(weights);

  return plan;
}

static int
compare_local_points(const void * a, const void * b) {

  return ((struct local_point *)a)->global_cell_id -
         ((struct local_point *)b)->global_cell_id;
}

/**
 * search for result source points for which the local_id and subdomain_id
 * is not available
 */
static void
detect_local_points(struct search_data_patch_smooth * data) {

   struct interpolation_method_patch_smooth * method_patch_smooth;
   method_patch_smooth = (struct interpolation_method_patch_smooth*)(data->method_stack[0]);
   struct domain * domain = method_patch_smooth->domain;
   struct communicator * comm = yac_get_domain_comm(yac_get_local_domain(method_patch_smooth->search));
   int comm_rank = yac_get_comm_rank(comm);

   struct local_point * local_points = NULL;
   unsigned local_points_array_size = 0;
   unsigned num_local_points = 0;

   // search for local points for which the local_id and subdomain_id is not
   // available
   for (unsigned i = 0; i < *(data->num_interpolated_cells); ++i ) {

      for (unsigned k = 0; k < data->weight_provenance[i].num_overlaps; ++k ) {

         if (data->weight_provenance[i].overlaps[k].rank == comm_rank &&
               data->weight_provenance[i].overlaps[k].local_cell_id == -2 ) {

            num_local_points++;
            ENSURE_ARRAY_SIZE(local_points, local_points_array_size, num_local_points);
            local_points[num_local_points-1].global_cell_id =
                  data->weight_provenance[i].overlaps[k].global_cell_id;
            local_points[num_local_points-1].tgt_cell_idx = i;
            local_points[num_local_points-1].overlap_idx  = k;
         }
      }
   }

   // if some points were found
   if (num_local_points > 0) {

      // sort the entries by their global ids (this is required by match_global_ids)
      qsort(local_points, num_local_points, sizeof(*local_points), compare_local_points);

      int * global_ids = xmalloc(num_local_points * sizeof(*global_ids));

      for (unsigned i = 0; i < num_local_points; ++i)
         global_ids[i] = local_points[i].global_cell_id;

      unsigned * matched_global_ids_idx;
      unsigned * local_ids;
      unsigned curr_num_matched_global_ids = 0;
      unsigned num_subdomains;

      matched_global_ids_idx = xmalloc(num_local_points * sizeof(*matched_global_ids_idx));
      local_ids = xmalloc(num_local_points * sizeof(*local_ids));

      num_subdomains = yac_get_num_subdomains(domain);

      // search for the global ids within the local data
      for (unsigned i = 0; i < num_subdomains; ++i) {

         yac_match_global_ids(domain, i, CELL, global_ids, num_local_points,
                              NULL, matched_global_ids_idx,
                              &curr_num_matched_global_ids, local_ids, 0);


         for (unsigned j = 0; j < curr_num_matched_global_ids; ++j) {

            unsigned l = matched_global_ids_idx[j];
            unsigned tgt_cell_idx = local_points[l].tgt_cell_idx;
            unsigned overlap_idx = local_points[l].overlap_idx;
            data->weight_provenance[tgt_cell_idx].overlaps[overlap_idx].local_cell_id =
                  local_ids[l];
            data->weight_provenance[tgt_cell_idx].overlaps[overlap_idx].subdomain_id = i;
            local_points[l].tgt_cell_idx = -1;
         }

         if (curr_num_matched_global_ids == num_local_points) {
            num_local_points = 0;
            break;
         }

         unsigned new_num_local_points = 0;

         // remove the points that have already been found
         for (unsigned j = 0; j < num_local_points; ++j) {

            if (local_points[j].tgt_cell_idx == -1) continue;

            if (j != new_num_local_points) {

               global_ids[new_num_local_points] = global_ids[j];
               local_points[new_num_local_points] = local_points[j];
            }

            new_num_local_points++;
         }

         num_local_points = new_num_local_points;
      }

      if (num_local_points != 0)
         yac_internal_abort_message("ERROR(detect_local_points) not all global ids were in "
                                    "the local data", __FILE__, __LINE__);

      free(matched_global_ids_idx);
      free(global_ids);
      free(local_ids);
   }

   free(local_points);
}

// -----------------------------------------------------------------------------

/**
 * finalising the search for the patch recovery
 *
 * call remove, reorder, generate plan, generate data request,
 * call next method, set_finish_callback
 *
 * in addition it could do the weight correction as well
 *
 */

static void
do_search_final_patch_smooth ( struct search_data_patch_smooth * data ) {

  // remove all cells that are interpolated by other source processes

  yac_quicksort_index(
    data->target_cell_ids_to_remove,
    (size_t)(data->num_target_cell_ids_to_remove), NULL );

  remove_cells ( data->num_target_cell_ids_to_remove,
                 data->target_cell_ids_to_remove, data );

  free(data->target_cell_ids_to_remove);

  // if not all cells can be interpolated

  unsigned num_interpolated_cells = data->num_interpolated_cells[0];

  if (num_interpolated_cells != data->num_cells) {

     // The criteria for cell_can_be_interpolated needs to be revised
     // Note that masks of source cells are not yet communicated to the master
     // nor are they used or stored.

     // move cells to the end for further treatment that cannot be interpolated

     reorder_cells ( data->global_ids, data->coordinates_xyz,
                     data->weight_provenance, num_interpolated_cells );
  }

  // detect local points for which the local_id and the subdomain_id is not known
  detect_local_points(data);

  int * remote_cells = NULL;
  int * remote_cell_ranks = NULL;
  unsigned num_remote_cells = 0;

  // Check for source cells required for the interpolation that are not
  // locally available.
  check_for_remote_cells ( &num_remote_cells, &remote_cells, &remote_cell_ranks, data );

  unsigned i, n;

  struct interpolation_method_patch_smooth * method_patch_smooth;
  method_patch_smooth = (struct interpolation_method_patch_smooth*)(data->method_stack[0]);


  if ( data->weight_provenance == NULL ) {

    // call the do search interpolation_method for the next method
    // TODO: more docu about why jumping out of the routine at this point

    if (data->method_stack[1] != NULL)
      data->method_stack[1]->vtable->do_search ( data->method_stack+1, data->plan_stack,
                                               data->global_ids+num_interpolated_cells,
                                               data->coordinates_xyz, data->tgt_location,
                                               data->num_cells,
                                               data->num_interpolated_cells+1,
                                               method_patch_smooth->data_request+1);
    free(data);

    if (method_patch_smooth->finish_callback != NULL)
        method_patch_smooth->finish_callback(method_patch_smooth->finish_user_data);

    return;
  }

  double * abscissa = NULL;
  unsigned abscissa_size = 0;
  unsigned abscissa_maxsize = 0;

  double * abscissa_3d = NULL;
  unsigned abscissa_3d_size = 0;
  unsigned abscissa_3d_maxsize = 0;

  struct xyz_triangle *triangle = NULL;
  struct xyz_polygon *polygon = NULL;

  unsigned triangle_maxsize = 0;
  unsigned polygon_maxsize = 0;

  double * sampling_points = NULL;
  unsigned sampling_points_size = 0;
  unsigned sampling_points_maxsize = 0;

  unsigned *num_total_gausspoints = NULL;
  unsigned gausspoints_maxsize = 0;

  double *PT = NULL;
  unsigned PT_size = 0;
  unsigned PT_maxsize = 0;

  for ( n = 0; n < data->num_cells; ++n ) {

     if (data->weight_provenance[n].cell_can_be_interpolated) {

        int polynom_order = method_patch_smooth->polynom_order;
        int gauss_order   = method_patch_smooth->gauss_order;
        double corner_weight = method_patch_smooth->corner_weight;

        unsigned num_triangles       = 0;
        unsigned num_polygons        = 0;
        unsigned num_sampling_points = 0;

        unsigned num_source_cells    = data->weight_provenance[n].num_overlaps;
        unsigned num_gauss_points    = yac_get_number_of_quadrature_points (gauss_order);
        unsigned num_coeff           = yac_get_num_polynomial_coefficients ( polynom_order );

        get_num_sampling_points ( data->weight_provenance[n], num_gauss_points,
              &num_sampling_points, &num_triangles, &num_polygons);

        // Here we some place to play around. In bays or close to a coast
        // (num_source_cells < 3) we could also keep the Gauss order low
        // with a preference to decrease the polynomial order to linear
        // or constant.

        // increase gauss order to get more points for the fit
        while ( num_sampling_points < 2*num_coeff && gauss_order < 7 ) {
           gauss_order++;
           num_gauss_points = yac_get_number_of_quadrature_points (gauss_order);
           get_num_sampling_points ( data->weight_provenance[n], num_gauss_points,
                 &num_sampling_points, &num_triangles, &num_polygons);
        }

        // decrease polynomial order to reduce required number of points
        while ( num_sampling_points < 2*num_coeff && polynom_order > 1 ) {
           polynom_order--;
           num_coeff = yac_get_num_polynomial_coefficients ( polynom_order );
        }
#ifdef YAC_VERBOSE_INT_PATCH_SMOOTH
        printf ("gauss order                         %d \n", gauss_order );
        printf ("polynom order                       %d \n", polynom_order );
        printf ("number of gauss points per triangle %d \n", num_gauss_points );
        printf ("number of polynomial coefficients   %d \n", num_coeff );
        printf ("total number of sampling points     %d \n", num_sampling_points );
        printf ("total number of source cells        %d \n", num_source_cells );
        printf ("total number of triangles in patch  %d \n", num_triangles );
        printf ("total number of polygons in patch   %d \n", num_polygons );
#endif
        // final test, abort message should never be reached
        if ( num_sampling_points < 2 * num_coeff )
           yac_internal_abort_message ( "ERROR: number of gauss points not sufficient", __FILE__, __LINE__ );

        abscissa_size = 2 * num_gauss_points;
        ENSURE_ARRAY_SIZE ( abscissa, abscissa_maxsize, abscissa_size );

        abscissa_3d_size = 3 * num_gauss_points;
        ENSURE_ARRAY_SIZE ( abscissa_3d, abscissa_3d_maxsize, abscissa_3d_size );

        sampling_points_size = 3 * num_sampling_points;
        ENSURE_ARRAY_SIZE ( sampling_points, sampling_points_maxsize, sampling_points_size );

        ENSURE_ARRAY_SIZE ( triangle, triangle_maxsize, num_triangles);
        ENSURE_ARRAY_SIZE ( polygon, polygon_maxsize, num_polygons);

        ENSURE_ARRAY_SIZE ( num_total_gausspoints, gausspoints_maxsize, num_source_cells);

        yac_triangle_gauss_legendre ( gauss_order, abscissa );

        for ( i = 0; i < num_gauss_points; ++ i ) {
           abscissa_3d[i*3+0] = abscissa[i*2+0];
           abscissa_3d[i*3+1] = abscissa[i*2+1];
           abscissa_3d[i*3+2] = 0.0;
        }

        unsigned itria = 0;
        unsigned ipoly = 0;

        for ( i = 0; i < num_source_cells; ++ i ) {

           size_t num_corners = data->weight_provenance[n].overlaps[i].SourceCell.num_corners;
           struct grid_cell * src_cell = &(data->weight_provenance[n].overlaps[i].SourceCell);

           if ( num_corners == 3 ) {
              triangle[itria].a[0] = src_cell->coordinates_xyz[0][0];
              triangle[itria].a[1] = src_cell->coordinates_xyz[0][1];
              triangle[itria].a[2] = src_cell->coordinates_xyz[0][2];
              triangle[itria].b[0] = src_cell->coordinates_xyz[1][0];
              triangle[itria].b[1] = src_cell->coordinates_xyz[1][1];
              triangle[itria].b[2] = src_cell->coordinates_xyz[1][2];
              triangle[itria].c[0] = src_cell->coordinates_xyz[2][0];
              triangle[itria].c[1] = src_cell->coordinates_xyz[2][1];
              triangle[itria].c[2] = src_cell->coordinates_xyz[2][2];

              num_total_gausspoints[i] = num_gauss_points ;

              ++itria;
           }
           else {

              // \todo get rid of this xmalloc/free

              polygon[ipoly].x = xmalloc(num_corners * sizeof(*(polygon[ipoly].x)));
              polygon[ipoly].y = xmalloc(num_corners * sizeof(*(polygon[ipoly].y)));
              polygon[ipoly].z = xmalloc(num_corners * sizeof(*(polygon[ipoly].z)));

              for ( size_t nc = 0; nc < num_corners; ++nc ) {
                 polygon[ipoly].x[nc] = src_cell->coordinates_xyz[nc][0];
                 polygon[ipoly].y[nc] = src_cell->coordinates_xyz[nc][1];
                 polygon[ipoly].z[nc] = src_cell->coordinates_xyz[nc][2];
              }

              num_total_gausspoints[i] =
                (unsigned)num_corners * num_gauss_points;

              polygon[ipoly].num_vertices = (unsigned)num_corners;
              ++ipoly;
           }
        }

        // transform gauss points into source grid cell triangles
        itria = 0;
        ipoly = 0;

        for ( i = 0; i < num_source_cells; ++ i ) {

           size_t num_corners = data->weight_provenance[n].overlaps[i].SourceCell.num_corners;

           if ( num_corners == 3 ) {
              yac_reference_to_xyz_triangle ( num_gauss_points, triangle[itria],
                                              abscissa_3d, &sampling_points[i*3*num_gauss_points] );
              ++itria;
           }
           else {
              yac_reference_to_xyz_polygon ( num_gauss_points, polygon[ipoly],
                                             abscissa_3d,
                                             &sampling_points[
                                                i*3*((unsigned)num_corners)*
                                                num_gauss_points] );
              ++ipoly;
           }
        }

        for ( i = 0; i < ipoly; ++i ) {
           free(polygon[i].x);
           free(polygon[i].y);
           free(polygon[i].z);
        }

        // if there are no search results for a requested cell, we do not know how the
        // other source processes handle this cell -> we cannot deal with it

        /* memory + reset for target weights */
        data->weight_provenance[n].weight =
          xmalloc ( num_source_cells * sizeof(*(data->weight_provenance[n].weight)) );
        for (unsigned j = 0; j < num_source_cells; ++j)
          data->weight_provenance[n].weight[j] = 0.0;

        // setup polygon coefficients memory
        PT_size = num_sampling_points*num_coeff;
        ENSURE_ARRAY_SIZE ( PT, PT_maxsize, PT_size);

        /* 1st) compute weights for target cell center only if necessary */
        if (corner_weight < 1.0) {

          // use target location as reference point (x0, y0, z0) in set_polynomial_terms
          // for getting PT
          /* Determine Polynomial terms PT for each target point */
          yac_set_polynomial_terms (
             polynom_order, num_sampling_points, sampling_points,
             data->coordinates_xyz[n], PT );

          yac_patch_P0weights_opt ( num_sampling_points, num_coeff, num_source_cells, num_total_gausspoints,
              PT, data->weight_provenance[n].weight );

        }

        /* 2nd) Get the weights for all corner points of the target cell if necessary */
        if ( 0.0 < corner_weight) {
          size_t num_corners = data->weight_provenance[n].TargetCell.num_corners;
          double ** corner_weights = (double **) xmalloc(num_corners*sizeof(double *));
#ifdef YAC_VERBOSE_INT_PATCH_SMOOTH
          printf ( "cell %i has %zu corners\n",n,num_corners );
#endif
          for (size_t corner = 0; corner < num_corners; ++corner) {
            corner_weights[corner] = (double*) xmalloc(num_source_cells*sizeof(double));
            yac_set_polynomial_terms ( polynom_order, num_sampling_points, sampling_points,
                data->weight_provenance[n].TargetCell.coordinates_xyz[corner], PT );
            yac_patch_P0weights_opt ( num_sampling_points, num_coeff, num_source_cells,
                num_total_gausspoints, PT, corner_weights[corner] );
#ifdef YAC_VERBOSE_INT_PATCH_SMOOTH
            for (unsigned k = 0; k < num_source_cells; ++k) {
              printf ("cell[%i], corner[%zu], source cell [%i], corner weights: %f \n",n,corner,k,corner_weights[corner][k]);
            }
            printf ( "------ next corner -------\n" );
#endif
          }

          /* 3rd) Compute the distance weights for the corners wrt. target cel center {{{ */
          double corner_distances[num_corners];
          double corner_distance_weights[num_corners];

          // placeholder for inverse distance sum
          double distance_sum = 0.0;

          for (size_t corner = 0; corner < num_corners; ++corner) {
            // compute corner locations in rad and compute the distance
            corner_distances[corner] = get_vector_angle(data->coordinates_xyz[n],
                data->weight_provenance[n].TargetCell.coordinates_xyz[corner]);
            distance_sum += 1.0 / corner_distances[corner];
          }
          distance_sum = 1.0 / distance_sum;
          // finally compute the distance weights for each corner
          for (size_t corner = 0; corner < num_corners; ++corner) {
            corner_distance_weights[corner] = 1.0 / corner_distances[corner]*distance_sum;
#ifdef YAC_VERBOSE_INT_PATCH_SMOOTH
            printf ( "corner_distance_weights[%zu] = %g\n",corner,corner_distance_weights[corner] );
#endif
          }

#ifdef YAC_VERBOSE_INT_PATCH_SMOOTH
          printf ( "------ ORIGINAL CENTER WEIGHT  -------\n" );
          for ( i = 0; i < num_source_cells; ++i )
            printf ("weight[%i]: %f \n", i, data->weight_provenance[n].weight[i]);
          printf ( "------ CORNER DIST WEIGHTES WEIGHTS -------\n" );
#endif
          /* 4th) attach the distance weights to the patch recovery weights of the corners */
          for ( i = 0; i < num_source_cells; ++i ) {
            double targetPointWeightAtSourceCell = data->weight_provenance[n].weight[i];

            // reset for summation
            data->weight_provenance[n].weight[i] = 0.0;

            for (size_t corner = 0; corner < num_corners; ++corner) {
              data->weight_provenance[n].weight[i] +=
                corner_distance_weights[corner]*corner_weights[corner][i];
            }
            /* 5th) attach the user given parameter to shift the interpolation between target center and corners */
            data->weight_provenance[n].weight[i] = corner_weight * data->weight_provenance[n].weight[i] + (1.0 - corner_weight)*targetPointWeightAtSourceCell;
          }
          /* }}} */
          for (size_t corner = 0; corner < num_corners; ++corner)
            free(corner_weights[corner]);
          free(corner_weights);
        }

#ifdef YAC_VERBOSE_INT_PATCH_SMOOTH
        printf ( "interpolation method: smooth smooth patch recovery\n" );
        printf ( "cell: %d\n",n );
        for ( i = 0; i < num_source_cells; ++i )
           printf ("weight[%i]: %f \n", i, data->weight_provenance[n].weight[i]);

        double weight_sum = 1.0;
        for ( i = 0; i < num_source_cells; ++i )
          weight_sum -= data->weight_provenance[n].weight[i];

        if ( weight_sum > 1.0e-8 ) {
          yac_internal_abort_message ( "ERROR: Sum of weights is larger than 1.0 \n",
                                 __FILE__, __LINE__);
        }
#endif
     }
  }

  free(PT);
  free(abscissa);
  free(abscissa_3d);
  free(polygon);
  free(triangle);
  free(sampling_points);
  free(num_total_gausspoints);

  //TODO free variables allocated by last do_search call

  //----------------------------------------------------------
  // generate a interpolation plan based on the collected data
  //----------------------------------------------------------

  data->plan_stack[0] = generate_interpolation_plan_patch_smooth ( data,
                                                            remote_cells,
                                                            num_remote_cells );

  // advance interpolation plan stack if an interpolation plan was generated

  if (data->plan_stack[0] != NULL) data->plan_stack++;

  unsigned num_pointsets;
  unsigned points_idx;

  points_idx = method_patch_smooth->points_idx;
  num_pointsets = method_patch_smooth->num_pointsets;

  // structure of data_request is given and cannot be modified

  method_patch_smooth->data_request[0] =
    xmalloc(num_pointsets * sizeof(*(method_patch_smooth->data_request[0])));

  method_patch_smooth->data_request[0][points_idx].num_values = num_remote_cells;
  method_patch_smooth->data_request[0][points_idx].global_ids = remote_cells;
  method_patch_smooth->data_request[0][points_idx].ranks = remote_cell_ranks;

  for (i = 0; i < num_pointsets; ++i) {
    if (i != points_idx) {
      method_patch_smooth->data_request[0][i].num_values = 0;
      method_patch_smooth->data_request[0][i].global_ids = NULL;
      method_patch_smooth->data_request[0][i].ranks = NULL;
    }
  }

  for ( n = 0; n < data->num_cells; ++n ) {
    for ( i = 0; i < data->weight_provenance[n].num_overlaps; ++i )
      yac_free_grid_cell(&(data->weight_provenance[n].overlaps[i].SourceCell));
    if ( data->weight_provenance[n].servant_ranks != NULL ) free(data->weight_provenance[n].servant_ranks);
    if ( data->weight_provenance[n].overlaps      != NULL ) free(data->weight_provenance[n].overlaps);
    if ( data->weight_provenance[n].weight        != NULL ) free(data->weight_provenance[n].weight);
    yac_free_grid_cell(&data->weight_provenance[n].TargetCell);
  }

  free(data->weight_provenance);

  data->num_cells -= num_interpolated_cells;

  data->coordinates_xyz += num_interpolated_cells;

  // call the do search interpolation_method for the next method

  if (data->method_stack[1] != NULL)
    data->method_stack[1]->vtable->do_search ( data->method_stack+1, data->plan_stack,
                                               data->global_ids+num_interpolated_cells,
                                               data->coordinates_xyz,
                                               data->tgt_location, data->num_cells,
                                               data->num_interpolated_cells+1,
                                               method_patch_smooth->data_request+1);
  free(data);

  if (method_patch_smooth->finish_callback != NULL)
      method_patch_smooth->finish_callback(method_patch_smooth->finish_user_data);
}

// ------------------------------------------------

static int
compare_overlaps(const void * a, const void * b) {

   struct overlap * w_a = (struct overlap *)a;
   struct overlap * w_b = (struct overlap *)b;

   int ret = w_a->global_cell_id - w_b->global_cell_id;

   if (ret == 0) ret = w_a->local_cell_id - w_b->local_cell_id;

   return ret;
}

static int compare_temp_overlaps(const void * a, const void * b) {

   struct overlap * w_a = (struct overlap *)a;
   struct overlap * w_b = (struct overlap *)b;

   int ret = w_a->global_cell_id - w_b->global_cell_id;

   if (ret == 0) ret = w_a->rank - w_b->rank;
   return ret;
}

static void
do_search_interpolation_method_patch_smooth_continue ( struct search_data_patch_smooth * user_data,
                                                unsigned allow_extrapolation ) {

  // 2nd part
  //
  // once all patch cells have been received by recv_callback_patch_smooth_cells
  // the patch cell list shall be complete.
  // now we can check whether the source cell information is complete for the
  // target cells. The master ranks send back a list of target cells, which can
  // be processed (are accepted) by the master. Thus, these can be erased on the
  // servant side (see recv_callback_accepts)

  unsigned * sends_rank_list = NULL;
  size_t sends_rank_list_size = 0;
  struct send_buffer * send_msg = NULL;

  size_t num_sends = 0;

  user_data->num_interpolated_cells[0] = 0;

  if ( user_data->weight_provenance == NULL ) return;

  struct weight_provenance * weight_provenance = user_data->weight_provenance;
  struct interpolation_method_patch_smooth * method_patch_smooth =
    (struct interpolation_method_patch_smooth *) (user_data->method_stack[0]);
  struct communicator * comm = yac_get_domain_comm(yac_get_local_domain(method_patch_smooth->search));
  unsigned comm_rank = yac_get_comm_rank(comm);

  for ( unsigned n = 0; n < user_data->num_cells; ++n ) {

    if ( weight_provenance[n].master_rank == comm_rank ) {

      for (unsigned m = 0; m < weight_provenance[n].num_other_src_ranks; ++m) {

        ENSURE_ARRAY_SIZE ( sends_rank_list, sends_rank_list_size, num_sends+1 );

        insertion_sort_uint ( weight_provenance[n].servant_ranks[m],
                              sends_rank_list, &num_sends );
      }
    }
  }

  send_msg = xmalloc(num_sends * sizeof(*send_msg));

  for ( size_t i = 0; i < num_sends; ++i ) {
    send_msg[i].ibuffer          = NULL;
    send_msg[i].buffer_size      = 0;
    send_msg[i].num_target_cells = 0;
  }

  for ( unsigned n = 0; n < user_data->num_cells; ++n ) {

     if ( weight_provenance[n].master_rank == comm_rank ) {

        unsigned i;
        if ( allow_extrapolation )
           i = 0;
        else {

           for ( i = 0; i < weight_provenance[n].num_overlaps; ++ i )
              if (yac_point_in_cell(
                    user_data->coordinates_xyz[n],
                    weight_provenance[n].overlaps[i].SourceCell) )
                 break;
        }

#ifdef YAC_DEBUG_PATCH
        if (weight_provenance[n].target_cell_id == 17418) {
          printf("MoHa: id %d nbr %d i %d\n", weight_provenance[n].target_cell_id, weight_provenance[n].num_overlaps, i);
          struct source_search_results const * source_target_relation =
            yac_get_search_results_for_tgt_cell(
              method_patch_smooth->search, weight_provenance[n].target_cell_id);
          struct grid_cell tgt_cell;
          yac_init_grid_cell(&tgt_cell);
          yac_get_grid_cell(yac_get_subdomain_grid(
            *source_target_relation->tgt_domain,
            source_target_relation->tgt_subdomain_idx),
            source_target_relation->local_tgt_cell_id, &tgt_cell);
          print_grid_cell(stderr, tgt_cell, "target cell");
          yac_free_grid_cell(&tgt_cell);
          printf("MoHa: point %.16f %.16f %.16f\n",
                 user_data->coordinates_xyz[n][0],
                 user_data->coordinates_xyz[n][1],
                 user_data->coordinates_xyz[n][2]);
          for (int i = 0; i < weight_provenance[n].num_overlaps; ++i) {
            print_grid_cell(stdout, weight_provenance[n].overlaps[i].SourceCell, "source cell");
            printf("MoHa: %d: %d %d\n", i,
                   weight_provenance[n].overlaps[i].global_cell_id,
                   yac_point_in_cell(
                      user_data->coordinates_xyz[n],
                      weight_provenance[n].overlaps[i].SourceCell));
          }
        }
#endif

        if ( i < weight_provenance[n].num_overlaps ) {

           // handling of target points that can be interpolated

           user_data->num_interpolated_cells[0]++;

           // flag target cell IDs as being interpolated

           weight_provenance[n].cell_can_be_interpolated = 1;

           for (unsigned j = 0; j < weight_provenance[n].num_other_src_ranks; ++j) {

              int index =
                 index_location_patch_smooth_uint(
                    num_sends, sends_rank_list,
                    weight_provenance[n].servant_ranks[j]);

              ENSURE_ARRAY_SIZE ( send_msg[index].ibuffer,
                                  send_msg[index].buffer_size,
                                  send_msg[index].num_target_cells + 1 );

              // store target cell IDs which can be erased on the servant side in send buffer

              send_msg[index].ibuffer[send_msg[index].num_target_cells++] =
                    weight_provenance[n].target_cell_id;

           }
           // reorder overlaps in accordance with increasing source cell id

           unsigned reorder = 0;

           for ( unsigned j = 1; j < weight_provenance[n].num_overlaps; ++j )
              if ( weight_provenance[n].overlaps[j].global_cell_id <=
                   weight_provenance[n].overlaps[j-1].global_cell_id ) reorder = 1;

           if ( reorder == 1 )
              qsort(weight_provenance[n].overlaps, weight_provenance[n].num_overlaps,
                    sizeof(*(weight_provenance[n].overlaps)), compare_overlaps);

           int last_valid_id = -1;

           for (unsigned j = 0; j < weight_provenance[n].num_overlaps; ++j) {

              if ( weight_provenance[n].overlaps[j].global_cell_id == last_valid_id ) {
                 weight_provenance[n].overlaps[j].local_cell_id = -1;
              } else {
                 last_valid_id = weight_provenance[n].overlaps[j].global_cell_id;
              }
           }

           remove_overlaps ( weight_provenance[n].overlaps,
                             &weight_provenance[n].num_overlaps );
        }

        else {
           // as target point is outside of the patch
           // flag target cell ID as not being interpolated

           weight_provenance[n].cell_can_be_interpolated = 0;
        }
     }
  }

  // send target IDs that can be treated

  for ( size_t i = 0; i < num_sends; ++i ) {

    // send data before sending header, this does not give a
    // conflict as messages are identified by their tag.

    if ( send_msg[i].num_target_cells > 0 ) {
      yac_comm_bsend(
         send_msg[i].ibuffer, send_msg[i].num_target_cells, COMM_INT,
         sends_rank_list[i], method_patch_smooth->tags.accepts_exchange, comm);

      free(send_msg[i].ibuffer);

    }

    // send header

    yac_comm_bsend(
       &send_msg[i].num_target_cells, 1, COMM_UINT, sends_rank_list[i],
       method_patch_smooth->tags.header2_exchange, comm );
  }

  free(sends_rank_list);
  free(send_msg);
}

static unsigned inline
translate_rank(unsigned rank, unsigned * ranks) {

   unsigned translated_rank = ranks[rank];
   if (translated_rank == -1)
      yac_internal_abort_message("ERROR: could not translate rank\n", __FILE__, __LINE__);

   return translated_rank;
}

static int compare_uint(const void * a, const void * b) {

  return ((*(unsigned*)a) > (*(unsigned*)b)) -
         ((*(unsigned*)a) < (*(unsigned*)b));
}

// -----------------------------------------------------------------------------

static void
do_search_interpolation_method_patch_smooth ( struct interpolation_method ** method,
                                       struct interpolation_plan_element ** plan_stack,
                                       int * global_ids, double (*coordinates_xyz)[3],
                                       enum yac_location tgt_location,
                                       unsigned num_cells,
                                       unsigned * num_interpolated_cells,
                                       struct interpolation_method_data_request ** data_request ) {

  if ( ( coordinates_xyz == NULL ) && num_cells > 0 )
    yac_internal_abort_message("ERROR: missing target point coordinates "
                  "(coordinates_xyz == NULL)", __FILE__, __LINE__);

  num_interpolated_cells[0] = 0;

  struct interpolation_method_patch_smooth * method_patch_smooth;
  method_patch_smooth = (struct interpolation_method_patch_smooth*)(method[0]);
  method_patch_smooth->data_request = data_request;

  struct domain * domain = method_patch_smooth->domain;
  unsigned num_subdomains = yac_get_num_subdomains(domain);

  struct weight_provenance *weight_provenance;
  weight_provenance = xmalloc ( num_cells * sizeof(*weight_provenance) );

  struct communicator * global_comm = yac_get_communicator(method_patch_smooth->search);
  unsigned global_comm_size = yac_get_comm_size(global_comm);
  unsigned * global_to_domain_ranks = xmalloc(global_comm_size *
                                              sizeof(*global_to_domain_ranks));
  for (unsigned i = 0; i < global_comm_size; ++i)
    global_to_domain_ranks[i] = -1;

  struct communicator * domain_comm =
    yac_get_domain_comm(yac_get_local_domain(method_patch_smooth->search));
  unsigned domain_comm_rank = yac_get_comm_rank(domain_comm);
  unsigned domain_comm_size = yac_get_comm_size(domain_comm);

  {
    unsigned * domain_to_global_ranks = xmalloc(domain_comm_size *
                                                sizeof(*domain_to_global_ranks));

    yac_comm_translate_ranks(global_comm, domain_comm, domain_to_global_ranks);
    for (unsigned i = 0; i < domain_comm_size; ++i)
      global_to_domain_ranks[domain_to_global_ranks[i]] = i;
    free(domain_to_global_ranks);
  }

  struct overlap * temp_overlaps = NULL;
  unsigned temp_overlaps_size = 0;
  unsigned num_temp_overlaps = 0;

  struct grid * grid;

  // Loop over all target cells

  for (unsigned n = 0; n < num_cells; ++n ) {

    struct source_search_results const * source_target_relation =
      yac_get_search_results_for_tgt_cell(method_patch_smooth->search, global_ids[n]);

    yac_init_grid_cell ( &(weight_provenance[n].TargetCell) );

    if (source_target_relation == NULL)
      yac_internal_abort_message("ERROR: there are no search results for a requested cell\n",
                                 __FILE__, __LINE__);

    weight_provenance[n].target_cell_id           = global_ids[n];
    weight_provenance[n].cell_can_be_interpolated = 0;
    weight_provenance[n].master_rank              = domain_comm_rank;
    weight_provenance[n].num_other_src_ranks      =
      source_target_relation->num_other_src_ranks;
    weight_provenance[n].servant_ranks            = NULL;
    weight_provenance[n].weight                   = NULL;
    weight_provenance[n].overlaps                 = NULL;

    // if there are no search results for a requested cell, we do not know how the
    // other source processes handle this cell -> we cannot deal with it

    if (source_target_relation == NULL)
       yac_internal_abort_message("ERROR: there are no search results for a requested cell\n",
             __FILE__, __LINE__);

    // initialise the list of source cells

    num_temp_overlaps = 0;

    for ( unsigned src_subdomain_idx = 0; src_subdomain_idx < num_subdomains;
          ++src_subdomain_idx ) {

       struct dep_list * neigh_dep_list;

       if (method_patch_smooth->extend_source_patch_smooth)
        neigh_dep_list =
          yac_get_cell_neigh_dep_list(
            yac_get_subdomain_grid(*domain, src_subdomain_idx));

       int const * global_src_ids = yac_get_global_ids ( domain,
             src_subdomain_idx, CELL );
       unsigned const * global_ranks =
             yac_get_global_ranks(domain, src_subdomain_idx, CELL);
       const unsigned num_overlapping_src_cells =
             source_target_relation->num_overlapping_src_cells_per_subdomain[src_subdomain_idx];
       const unsigned * overlapping_src_cells =
             source_target_relation->overlapping_src_cells[src_subdomain_idx];

       struct mask *** masks = method_patch_smooth->masks;

       unsigned points_idx = method_patch_smooth->points_idx;

       int use_mask = method_patch_smooth->use_source_mask &&
                      (masks != NULL) &&
                      (masks[src_subdomain_idx] != NULL) &&
                      (masks[src_subdomain_idx][points_idx] != NULL);

       for (unsigned j = 0; j < num_overlapping_src_cells; ++j ) {

          // Perform mask handling for source cells already here and
          // do not consider halo cells for the weights to avoid duplication

          if (((global_ranks == NULL) ||
               (global_ranks[overlapping_src_cells[j]] == -1)) &&
              (!use_mask ||
               !masks[src_subdomain_idx][points_idx]->mask[overlapping_src_cells[j]])) {

            ENSURE_ARRAY_SIZE(temp_overlaps, temp_overlaps_size,
              num_temp_overlaps + 1);

            temp_overlaps[num_temp_overlaps].local_cell_id  = overlapping_src_cells[j];
            temp_overlaps[num_temp_overlaps].subdomain_id   = src_subdomain_idx;
            temp_overlaps[num_temp_overlaps].global_cell_id = global_src_ids[overlapping_src_cells[j]];
            temp_overlaps[num_temp_overlaps].rank           = domain_comm_rank;
            ++num_temp_overlaps;
          }

          if (method_patch_smooth->extend_source_patch_smooth) {

             size_t num_neigh =
                yac_get_num_dependencies_of_element(
                   neigh_dep_list, (size_t)overlapping_src_cells[j]);
             unsigned const * neigh =
                yac_get_dependencies_of_element(
                   neigh_dep_list, (size_t)overlapping_src_cells[j]);

             for ( size_t i = 0; i < num_neigh; ++i) {

                if (use_mask &&
                    masks[src_subdomain_idx][points_idx]->mask[neigh[i]])
                  continue;

                ENSURE_ARRAY_SIZE(temp_overlaps, temp_overlaps_size,
                  num_temp_overlaps + 1);

                temp_overlaps[num_temp_overlaps].local_cell_id  = neigh[i];
                temp_overlaps[num_temp_overlaps].subdomain_id   = src_subdomain_idx;
                temp_overlaps[num_temp_overlaps].global_cell_id = global_src_ids[neigh[i]];
                if ((global_ranks == NULL) || (global_ranks[neigh[i]] == -1))
                  temp_overlaps[num_temp_overlaps].rank = domain_comm_rank;
                else
                  temp_overlaps[num_temp_overlaps].rank =
                    global_ranks[neigh[i]];
                ++num_temp_overlaps;
             }

          } // if (method_patch_smooth->extend_source_patch_smooth)
       } // loop over j -> num_overlapping_src_cells
    } // loop over src_subdomain_idx

    if (method_patch_smooth->extend_source_patch_smooth && num_temp_overlaps > 0) {

      yac_mergesort(temp_overlaps, num_temp_overlaps, sizeof(*temp_overlaps),
                    compare_temp_overlaps);

      // remove duplicated overlaps
      unsigned j = 0;
      for (unsigned i = 1; i < num_temp_overlaps; ++i) {

        if (temp_overlaps[i].global_cell_id == temp_overlaps[j].global_cell_id)
          continue;

        if (i != ++j) temp_overlaps[j] = temp_overlaps[i];
      }

      num_temp_overlaps = j + 1;
    }

    // allocate memory for weights and associated provenance data
    // probably we only have to store provenance info if we do not
    // stay local. If we are reaching the halo we allocated more
    // memory than needed. But doing this already here avoid some
    // additional costly checking in loops further down.

    weight_provenance[n].overlaps =
          xmalloc(num_temp_overlaps * sizeof(*(weight_provenance[n].overlaps)));

    memcpy(weight_provenance[n].overlaps, temp_overlaps,
           num_temp_overlaps * sizeof(*(weight_provenance[n].overlaps)));

    // store current size of weight_provenance[n].overlaps
    weight_provenance[n].num_overlaps = num_temp_overlaps;

    for (unsigned i = 0; i < num_temp_overlaps; ++i) {

       yac_init_grid_cell(&(weight_provenance[n].overlaps[i].SourceCell));

       yac_get_grid_cell(yac_get_subdomain_grid(*domain, temp_overlaps[i].subdomain_id ),
                         weight_provenance[n].overlaps[i].local_cell_id,
                         &(weight_provenance[n].overlaps[i].SourceCell));
    }

    // Build target cell to get its corner coordinates

    grid = yac_get_subdomain_grid ( *source_target_relation->tgt_domain,
                                    source_target_relation->tgt_subdomain_idx );

    yac_get_grid_cell ( grid, source_target_relation->local_tgt_cell_id, &(weight_provenance[n].TargetCell) );

#ifdef YAC_VERBOSE_INT_PATCH_SMOOTH
    for (size_t i = 0; i < weight_provenance[n].TargetCell.num_corners; ++i) {
      printf( "CORNERLOOP corner_x_coordinates[%d][%zu]:%g\n",n,i,weight_provenance[n].TargetCell.coordinates_x[i] );
      printf( "CORNERLOOP corner_y_coordinates[%d][%zu]:%g\n",n,i,weight_provenance[n].TargetCell.coordinates_y[i] );
    } // for ( i < TargetCell.num_corners)
    printf ( "CORNER number[%d] : %zu\n",n,weight_provenance[n].TargetCell.num_corners );
#endif

    // set up prerequisites for communication among source processes
    //
    // check whether we are alone or if we have to share information
    // with other sources for this particular target cell.
    // in case we have to share information we have to determine
    // master and servants for each target cells

    if (source_target_relation->num_other_src_ranks > 0) {

      for (unsigned i=0; i < source_target_relation->num_other_src_ranks; ++i)
        weight_provenance[n].master_rank =
          MIN(weight_provenance[n].master_rank,
              translate_rank(source_target_relation->other_src_ranks[i],
                             global_to_domain_ranks));

      if ( domain_comm_rank == weight_provenance[n].master_rank ) {

        weight_provenance[n].servant_ranks =
          xmalloc ( source_target_relation->num_other_src_ranks *
                    sizeof(*(weight_provenance[n].servant_ranks)) );

        for (unsigned i = 0; i < source_target_relation->num_other_src_ranks;
             ++i)
          weight_provenance[n].servant_ranks[i] =
            translate_rank(source_target_relation->other_src_ranks[i],
                           global_to_domain_ranks);
      }
    }
  } // for ( n = 0; n < num_cells; ++n )

  free(temp_overlaps);

  // from here on we work with the weight_provenance data, which does not
  // contain any halo cells

  unsigned * sends_rank_list    = NULL;
  size_t sends_rank_list_size = 0;
  unsigned num_receives;
  size_t num_sends = 0;

  // determine the send and receive operations

  unsigned * receives_rank_list = NULL;
  size_t receives_rank_list_size = 0;
  unsigned temp_num_receives = 0;

  for (unsigned n = 0; n < num_cells; ++n) {

    if ( weight_provenance[n].num_other_src_ranks != 0 ) {

      // prepare exchange among source cells for this target.
      // note that master_rank can be different for individual target
      // cells.

      if ( weight_provenance[n].master_rank == domain_comm_rank ) {

        // build/fill receive lists The receive list itself is not
        // used. It is mainly to get the correct value for num_receives

        ENSURE_ARRAY_SIZE( receives_rank_list, receives_rank_list_size,
                           temp_num_receives +
                           weight_provenance[n].num_other_src_ranks );

        memcpy(receives_rank_list + temp_num_receives,
               weight_provenance[n].servant_ranks,
               weight_provenance[n].num_other_src_ranks *
               sizeof(*receives_rank_list));

        temp_num_receives += weight_provenance[n].num_other_src_ranks;

      } else {

        // build/fill send lists

        ENSURE_ARRAY_SIZE(sends_rank_list, sends_rank_list_size, num_sends+1);

        sends_rank_list[num_sends++] = weight_provenance[n].master_rank;
      }
    }
  }

  // sort receive ranks
  yac_mergesort(receives_rank_list, temp_num_receives,
                sizeof(*receives_rank_list), compare_uint);

  // count number of unique entries in receives_rank_list
  num_receives = temp_num_receives > 0;
  for (unsigned i = 1; i < temp_num_receives; ++i)
     if (receives_rank_list[i] != receives_rank_list[i-1])
        ++num_receives;

  free(receives_rank_list);

  // sort send ranks
  yac_mergesort(sends_rank_list, num_sends, sizeof(*sends_rank_list),
                compare_uint);

  // remove duplicated ranks
  yac_remove_duplicates_uint(sends_rank_list, &num_sends);

  sends_rank_list =
    xrealloc(sends_rank_list, num_sends * sizeof(*sends_rank_list));

  // store data that is to be passed to do_search_final_patch_smooth (via
  // recv_callback_patch_smooth_cells)
  // setup of search data object {{{
  struct search_data_patch_smooth * user_data;
  user_data                       = xmalloc(1 * sizeof(*user_data));
  user_data->method_stack                        = method;
  user_data->plan_stack                          = plan_stack;
  user_data->global_ids                          = global_ids;
  user_data->coordinates_xyz                     = coordinates_xyz;
  user_data->tgt_location                        = tgt_location;
  user_data->num_cells                           = num_cells;
  user_data->num_interpolated_cells              = num_interpolated_cells;
  user_data->num_patch_smooth_cells_messages_to_receive = num_receives;
  user_data->num_accepts_messages_to_receive     = (unsigned)num_sends;
  user_data->target_cell_ids_to_remove           = NULL;
  user_data->num_target_cell_ids_to_remove       = 0;
  user_data->weight_provenance                   = weight_provenance;

  // if we do not require any weights from other source processes, we have to call
  // do_search_interpolation_method_patch_smooth_continue here in order for it to not
  // interfere with a call to do_search_final_patch_smooth from recv_callback_accepts
  if (num_receives == 0)
    do_search_interpolation_method_patch_smooth_continue(
      user_data, method_patch_smooth->allow_extrapolation );

  // fill send buffer

  struct send_buffer * send_msg = NULL;

  if ( num_sends > 0 ) {

     send_msg = xcalloc ( num_sends, sizeof(*send_msg) );

     for ( size_t index = 0; index < num_sends; ++index ) {
         send_msg[index].buffer_size = 0;
         send_msg[index].buffer_array_size = 0;
         send_msg[index].position = 0;
     }

     // find the correct size

     for ( unsigned n = 0; n < num_cells; ++n ) {

        if ( ( weight_provenance[n].master_rank != domain_comm_rank ) &&
             ( weight_provenance[n].num_other_src_ranks != 0    ) ) {

           int index =
              index_location_patch_smooth_uint(
                 num_sends, sends_rank_list, weight_provenance[n].master_rank);

           send_msg[index].buffer_size +=
              (size_t)yac_comm_pack_size(
                 2*weight_provenance[n].num_overlaps + 2, COMM_INT,
                 domain_comm);
           send_msg[index].buffer_size +=
              (size_t)yac_comm_pack_size(
                 weight_provenance[n].num_overlaps, COMM_UINT64_T, domain_comm);

           for ( unsigned i = 0; i < weight_provenance[n].num_overlaps; ++i ) {
              size_t num_corners =
                 weight_provenance[n].overlaps[i].SourceCell.num_corners;
              send_msg[index].buffer_size +=
                 (size_t)yac_comm_pack_size(num_corners, COMM_INT, domain_comm);
              send_msg[index].buffer_size +=
                 (size_t)yac_comm_pack_size(
                    2*num_corners, COMM_DBLE, domain_comm);
           }

        }
     }

     // allocate sufficient memory

     for ( size_t index = 0; index < num_sends; ++index )
        ENSURE_ARRAY_SIZE(send_msg[index].cbuffer,
                          send_msg[index].buffer_array_size,
                          send_msg[index].buffer_size);

     // incrementally fill send buffer

     for ( unsigned n = 0; n < num_cells; ++n ) {

        if ( ( weight_provenance[n].master_rank != domain_comm_rank ) &&
             ( weight_provenance[n].num_other_src_ranks != 0    ) ) {

           int index =
              index_location_patch_smooth_uint(
                 num_sends, sends_rank_list, weight_provenance[n].master_rank);

           yac_comm_pack(&(weight_provenance[n].target_cell_id), 1, COMM_INT,
                         send_msg[index].cbuffer, send_msg[index].buffer_size,
                         &send_msg[index].position, domain_comm);

           yac_comm_pack(&(weight_provenance[n].num_overlaps), 1, COMM_UINT,
                         send_msg[index].cbuffer, send_msg[index].buffer_size,
                         &send_msg[index].position, domain_comm);

           for ( unsigned i = 0; i < weight_provenance[n].num_overlaps; ++i ) {

               uint64_t num_corners = (uint64_t)weight_provenance[n].overlaps[i].SourceCell.num_corners;

               yac_comm_pack(&(weight_provenance[n].overlaps[i].rank), 1, COMM_INT,
                             send_msg[index].cbuffer, send_msg[index].buffer_size,
                             &(send_msg[index].position), domain_comm);

               yac_comm_pack(&(weight_provenance[n].overlaps[i].global_cell_id), 1, COMM_INT,
                             send_msg[index].cbuffer, send_msg[index].buffer_size,
                             &send_msg[index].position, domain_comm);

               yac_comm_pack(&num_corners, 1, COMM_UINT64_T,
                             send_msg[index].cbuffer, send_msg[index].buffer_size,
                             &send_msg[index].position, domain_comm);

               int edge_type[num_corners];

               for ( uint64_t inum = 0; inum < num_corners; ++inum )
                  edge_type[inum] = weight_provenance[n].overlaps[i].SourceCell.edge_type[inum];

               yac_comm_pack(edge_type, num_corners, COMM_INT,
                             send_msg[index].cbuffer, send_msg[index].buffer_size,
                             &send_msg[index].position, domain_comm);

               yac_comm_pack(weight_provenance[n].overlaps[i].SourceCell.coordinates_x, num_corners, COMM_DBLE,
                             send_msg[index].cbuffer, send_msg[index].buffer_size,
                             &send_msg[index].position, domain_comm);

               yac_comm_pack(weight_provenance[n].overlaps[i].SourceCell.coordinates_y, num_corners, COMM_DBLE,
                             send_msg[index].cbuffer, send_msg[index].buffer_size,
                             &send_msg[index].position, domain_comm);
           }

           send_msg[index].num_target_cells++;

        }
     }

     // We expect an answer from the master rank in the second part in any case

     yac_comm_recv_callback ( 1, COMM_UINT, COMM_ANYSOURCE,
                              method_patch_smooth->tags.header2_exchange,
                              domain_comm, user_data, recv_callback_accepts, NULL,
                              MSG_PRIO_HIGH );
  }

  for ( size_t i = 0; i < num_sends; ++i ) {

     // send data before sending header, this does not give a
     // conflict as messages are identified by their tag.

     if ( send_msg[i].buffer_size > 0 ) {

        // send data
        yac_comm_bsend(
           send_msg[i].cbuffer, send_msg[i].buffer_size, COMM_PACKED,
           sends_rank_list[i], method_patch_smooth->tags.patch_cells_exchange,
           domain_comm);

        free(send_msg[i].cbuffer);
     }

     // send header

     {
       unsigned header[2] = {send_msg[i].num_target_cells,
                             (unsigned)(send_msg[i].buffer_size)};
       yac_comm_bsend(&header, 2, COMM_UINT, sends_rank_list[i],
                      method_patch_smooth->tags.header1_exchange, domain_comm);
     }
  }

  free(sends_rank_list);
  free(send_msg);
  free(global_to_domain_ranks);

  // receive first header to get the length of data, all
  // following header messages are received inside recv_callback_patch_smooth_cells
  // for a well defined source use receives_rank_list[0], note
  // that these are currently freed and not available.

  if ( num_receives > 0 )
    yac_comm_recv_callback ( 2, COMM_UINT, COMM_ANYSOURCE,
                             method_patch_smooth->tags.header1_exchange,
                             domain_comm, user_data, recv_callback_patch_smooth_cells, NULL,
                             MSG_PRIO_HIGH );

  // do_search_final_patch_smooth and do_search_interpolation_method_patch_smooth_continue
  // are called by the callback function in case
  // messages have to be processed from other source ranks. If no messages
  // are expected we call do_search_final_patch_smooth here.

  if ( num_receives == 0 && num_sends == 0 )
    do_search_final_patch_smooth ( user_data );
}

// -----------------------------------------------------------------------------

static void
enddef_interpolation_method_patch_smooth ( struct interpolation_method ** method ) {

  struct interpolation_method_patch_smooth * method_patch_smooth;
  method_patch_smooth = (struct interpolation_method_patch_smooth*)(method[0]);

  struct communicator * comm =
    yac_get_domain_comm(yac_get_local_domain(method_patch_smooth->search));

  while(yac_comm_wait(comm, method_patch_smooth->tags.header1_exchange) ||
        yac_comm_wait(comm, method_patch_smooth->tags.patch_cells_exchange) ||
        yac_comm_wait(comm, method_patch_smooth->tags.header2_exchange));

  if (method[1] != NULL)
    method[1]->vtable->enddef(method + 1);
}

// -----------------------------------------------------------------------------

static void
get_source_exchange_data_interpolation_method_patch_smooth (
  struct interpolation_method ** method,
  struct interpolation_method_data_request *** data_request ) {

  struct interpolation_method_patch_smooth * method_patch_smooth;

  method_patch_smooth = (struct interpolation_method_patch_smooth*)(method[0]);

  *data_request = method_patch_smooth->data_request;
  method_patch_smooth->data_request = NULL;
}

// -----------------------------------------------------------------------------

static void
delete_interpolation_method_patch_smooth(struct interpolation_method * method) {
  free(method);
}

// -----------------------------------------------------------------------------

static struct global_search *
get_global_search(struct interpolation_method * method) {

  return ((struct interpolation_method_patch_smooth*)(method))->search;
}

// -----------------------------------------------------------------------------

static void
recv_callback_patch_smooth_cells_cont ( struct communicator * comm,
                                 struct comm_message msg,
                                 void * user_data ) {

  struct temp_recv_patch_smooth_cells * temp_data =
    (struct temp_recv_patch_smooth_cells *)user_data;
  struct search_data_patch_smooth * data = temp_data->data;
  struct interpolation_method_patch_smooth * method_patch_smooth =
    (struct interpolation_method_patch_smooth*)(data->method_stack[0]);
  unsigned num_target_cells   = temp_data->num_target_cells;

  free(temp_data);

  int position = 0;

  for ( unsigned n = 0; n < num_target_cells; ++n ) {

     unsigned m;
     int target_cell_id;
     unsigned num_overlaps;

     yac_comm_unpack(msg.buffer, msg.count, &position,
                     &target_cell_id, 1, COMM_INT, comm);

     yac_comm_unpack(msg.buffer, msg.count, &position,
                     &num_overlaps, 1, COMM_UINT, comm);

     for ( m = 0; m < data->num_cells; ++m )
       if ( target_cell_id == data->weight_provenance[m].target_cell_id ) break;

     if ( m == data->num_cells ) continue;

     // increase size of data->weight_provenance[m].overlaps

     data->weight_provenance[m].overlaps =
        xrealloc ( data->weight_provenance[m].overlaps,
                 ( data->weight_provenance[m].num_overlaps + num_overlaps ) *
                 sizeof(*(data->weight_provenance[m].overlaps)) );

     unsigned offset = data->weight_provenance[m].num_overlaps;
     data->weight_provenance[m].num_overlaps += num_overlaps;

     for ( unsigned i = 0; i < num_overlaps; ++i ) {

        yac_comm_unpack(msg.buffer, msg.count, &position,
                        &(data->weight_provenance[m].overlaps[offset+i].rank),
                        1, COMM_INT, comm);
        yac_comm_unpack(msg.buffer, msg.count, &position,
                        &(data->weight_provenance[m].overlaps[offset+i].global_cell_id),
                        1, COMM_INT, comm);
        uint64_t num_corners;
        yac_comm_unpack(msg.buffer, msg.count, &position, &num_corners,
                        1, COMM_UINT64_T, comm);
        data->weight_provenance[m].overlaps[offset+i].SourceCell.num_corners = (size_t)num_corners;

        data->weight_provenance[m].overlaps[offset+i].SourceCell.array_size    = (size_t)num_corners;
        data->weight_provenance[m].overlaps[offset+i].local_cell_id            = -2;

        data->weight_provenance[m].overlaps[offset+i].SourceCell.edge_type     =
          xmalloc ( num_corners * sizeof(*(data->weight_provenance[m].overlaps[offset+i].SourceCell.edge_type)) );

        data->weight_provenance[m].overlaps[offset+i].SourceCell.coordinates_x =
          xmalloc ( num_corners * sizeof(*(data->weight_provenance[m].overlaps[offset+i].SourceCell.coordinates_x)) );
        data->weight_provenance[m].overlaps[offset+i].SourceCell.coordinates_y =
          xmalloc ( num_corners * sizeof(*(data->weight_provenance[m].overlaps[offset+i].SourceCell.coordinates_y)) );

        data->weight_provenance[m].overlaps[offset+i].SourceCell.coordinates_xyz =
          xmalloc ( num_corners * sizeof(*(data->weight_provenance[m].overlaps[offset+i].SourceCell.coordinates_xyz)) );

        yac_comm_unpack(msg.buffer, msg.count, &position,
                        data->weight_provenance[m].overlaps[offset+i].SourceCell.edge_type,
                        num_corners, COMM_INT, comm);
        yac_comm_unpack(msg.buffer, msg.count, &position,
                        data->weight_provenance[m].overlaps[offset+i].SourceCell.coordinates_x,
                        num_corners, COMM_DBLE, comm);
        yac_comm_unpack(msg.buffer, msg.count, &position,
                        data->weight_provenance[m].overlaps[offset+i].SourceCell.coordinates_y,
                        num_corners, COMM_DBLE, comm);

        for ( uint64_t nc = 0; nc < num_corners; ++nc)
           LLtoXYZ(data->weight_provenance[m].overlaps[offset+i].SourceCell.coordinates_x[nc],
                   data->weight_provenance[m].overlaps[offset+i].SourceCell.coordinates_y[nc],
                   data->weight_provenance[m].overlaps[offset+i].SourceCell.coordinates_xyz[nc]);
     }
  }

  // send the next header message

  // Even though the following part looks rather simple, you have to be really
  // careful when changing it!
  //
  // do_search_final_patch_smooth has to be called once all accept messages and all
  // patch_cell messages have been received. It is only allowed to be called
  // ONCE by EITHER recv_callback_accepts or recv_callback_patch_smooth_cells. It is
  // possible that both routines are on the stack. So you have to ensure, that
  // only one call on the stack sees:
  //
  //   "data->num_accepts_messages_to_receive == 0 &&
  //    data->num_patch_smooth_cells_messages_to_receive == 0"
  //
  // On the other hand you also have to ensure that when calling
  // comm_recv_callback the respective message counter
  // (num_accepts_messages_to_receive or num_patch_smooth_cells_messages_to_receive)
  // is correct. Otherwise comm_recv_callback will be called to often,
  // which causes a deadlock in enddef_interpolation_method_patch_smooth.

  if ( data->num_patch_smooth_cells_messages_to_receive > 1 ) {

    data->num_patch_smooth_cells_messages_to_receive--;

    yac_comm_recv_callback ( 2, COMM_UINT, COMM_ANYSOURCE,
                             method_patch_smooth->tags.header1_exchange,
                             comm, data, recv_callback_patch_smooth_cells, NULL,
                             MSG_PRIO_HIGH );

  } else {

    // num_patch_smooth_cells_messages_to_receive must be decreased after
    // do_search_interpolation_method_patch_smooth_continue was called, because
    // otherwise it would be possible that recv_callback_accepts might call
    // do_search_final_patch_smooth before do_search_interpolation_method_patch_smooth_continue
    // was finished, which is mandatory

    do_search_interpolation_method_patch_smooth_continue ( data, method_patch_smooth->allow_extrapolation );

    data->num_patch_smooth_cells_messages_to_receive--;

    if ( data->num_accepts_messages_to_receive == 0 &&
         data->num_patch_smooth_cells_messages_to_receive == 0 )
      do_search_final_patch_smooth ( data );
  }
}

// -----------------------------------------------------------------------------

static void
recv_callback_patch_smooth_cells ( struct communicator * comm,
                            struct comm_message msg,
                            void * user_data ) {

  unsigned num_target_cells   = ((unsigned *)(msg.buffer))[0];
  unsigned packed_buffer_size = ((unsigned *)(msg.buffer))[1];

  struct search_data_patch_smooth * data = (struct search_data_patch_smooth*) user_data;
  struct interpolation_method_patch_smooth * method_patch_smooth =
    (struct interpolation_method_patch_smooth*)(data->method_stack[0]);

  struct temp_recv_patch_smooth_cells * temp_data = xmalloc(1 * sizeof(*temp_data));

  temp_data->data = data;
  temp_data->num_target_cells  = num_target_cells;

  if ( packed_buffer_size > 0 ) {

    // receive owners (ranks) of source cell IDs, source cell IDs, and number of
    // vertices per source cell
    yac_comm_recv_callback(packed_buffer_size, COMM_PACKED, msg.src_rank,
                           method_patch_smooth->tags.patch_cells_exchange, comm,
                           temp_data, recv_callback_patch_smooth_cells_cont, NULL,
                           MSG_PRIO_HIGH);

  } else {

    struct comm_message temp_msg = msg;
    temp_msg.buffer = xmalloc(0);
    temp_msg.type = COMM_PACKED;
    temp_msg.count = 0;
    temp_msg.tag = method_patch_smooth->tags.patch_cells_exchange;
    recv_callback_patch_smooth_cells_cont(comm, temp_msg, temp_data);
    free(temp_msg.buffer);
  }
}

// -----------------------------------------------------------------------------

static void
recv_callback_accepts_cont ( struct communicator * comm,
                             struct comm_message message,
                             void * user_data ) {

  struct search_data_patch_smooth * data = (struct search_data_patch_smooth*) user_data;
  struct interpolation_method_patch_smooth * method_patch_smooth =
    (struct interpolation_method_patch_smooth*)(data->method_stack[0]);

  unsigned num_target_cells = message.count;

  // receive list of target cell IDs that can be processed by the master

  if ( num_target_cells > 0 ) {

    data->target_cell_ids_to_remove = xrealloc(data->target_cell_ids_to_remove,
                                             (data->num_target_cell_ids_to_remove +
                                              num_target_cells) *
                                              sizeof(*(data->target_cell_ids_to_remove)));

    memcpy(data->target_cell_ids_to_remove +
           data->num_target_cell_ids_to_remove, message.buffer,
           num_target_cells * sizeof(*(data->target_cell_ids_to_remove)));

    data->num_target_cell_ids_to_remove += num_target_cells;
  }

  // send the next header message

  // Even though the following part looks rather simple, you have to be really
  // careful when changing it!
  //
  // do_search_final_patch_smooth has to be called once all accept messages and all
  // patch_cell messages have been received. It is only allowed to be called
  // ONCE by EITHER recv_callback_accepts or recv_callback_patch_smooth_cells. It is
  // possible that both routines are on the stack. So you have to ensure, that
  // only one call on the stack sees:
  //
  //    "data->num_accepts_messages_to_receive == 0 &&
  //     data->num_patch_smooth_cells_messages_to_receive == 0"
  //
  // On the other hand you also have to ensure that when calling
  // comm_recv_callback the respective message counter
  // (num_accepts_messages_to_receive or num_patch_smooth_cells_messages_to_receive)
  // is correct. Otherwise comm_recv_callback will be called to often,
  // which causes a deadlock in enddef_interpolation_method_patch_smooth.

  data->num_accepts_messages_to_receive--;

  if ( data->num_accepts_messages_to_receive > 0 ) {

    yac_comm_recv_callback ( 1, COMM_UINT, COMM_ANYSOURCE,
                             method_patch_smooth->tags.header2_exchange,
                             comm, user_data, recv_callback_accepts, NULL,
                             MSG_PRIO_HIGH );

  } else if ( data->num_patch_smooth_cells_messages_to_receive == 0) {

    do_search_final_patch_smooth ( data );
  }
}

// -----------------------------------------------------------------------------

static void
recv_callback_accepts ( struct communicator * comm,
                        struct comm_message message,
                        void * user_data ) {

  struct search_data_patch_smooth * data = (struct search_data_patch_smooth*) user_data;
  struct interpolation_method_patch_smooth * method_patch_smooth =
    (struct interpolation_method_patch_smooth*)(data->method_stack[0]);

  unsigned num_target_cells = *(unsigned *)(message.buffer);

  // receive list of target cell IDs that can be processed by the master

  if ( num_target_cells > 0 ) {

    yac_comm_recv_callback(num_target_cells, COMM_INT, message.src_rank,
                           method_patch_smooth->tags.accepts_exchange, comm, user_data,
                           recv_callback_accepts_cont, NULL, MSG_PRIO_HIGH);
  } else {

    struct comm_message temp_msg = message;
    temp_msg.buffer = xmalloc(0);
    temp_msg.type = COMM_INT;
    temp_msg.count = 0;
    temp_msg.tag = method_patch_smooth->tags.accepts_exchange;
    recv_callback_accepts_cont(comm, temp_msg, user_data);
    free(temp_msg.buffer);
  }
}

// -----------------------------------------------------------------------------

static void
set_finish_callback ( struct interpolation_method * method,
                      void (*callback)(void * user_data),
                      void * user_data ) {

  struct interpolation_method_patch_smooth * method_patch_smooth;

  method_patch_smooth = (struct interpolation_method_patch_smooth*)method;

  method_patch_smooth->finish_callback = callback;
  method_patch_smooth->finish_user_data = user_data;
}

