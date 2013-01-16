#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include "grid.h"
#include "interpolation_method.h"
#include "interpolation_method_conserv.h"
#include "interpolation_plan.h"
#include "clipping.h"
#include "search.h"
#include "global_search.h"
#include "ensure_array_size.h"
#include "utils.h"

#define SWAP(x, y) ((x)^=(y),(y)^=(x),(x)^=(y))

/**
 * \file
 * \brief implementation of the 1st order conservative remapping method
 *
 * The Algorithm starts by matching the given target cells with the
 * local source cells. The locally found target cells are matched with the
 * results on the other source processes (\ref exchange_results_init).
 * Afterwards the found target cells are removed from all lists on all processes
 * except for the process, which the respective target cell was assigned to.
 * (see \ref do_search_interpolation_method_conserv and \ref do_search_continue_conserv)
 *
 * Intersection polygons between source and target cells are determined and
 * the area is calculated for each of these polygon under the assumption
 * that the edges of the polygon follow great circles. The areas are normalised
 * and corrected such that the sum of the partial weights equals 1.0 up to
 * numerical precision (1.0e-15).
 * 
 *  \todo make use of check_mask
 *
 */

enum masked {
   NOT_MASKED     = 0, // associated source cells are not masked
   PARTIAL_MASKED = 1, // associated source cells are partially masked
   MASKED         = 2, // all associated cells are masked
};

// -----------------------------------------------------------------------------

static void
do_search_interpolation_method_conserv ( struct interpolation_method ** method,
                                         struct interpolation_plan_element ** plan_stack,
                                         int * global_ids, double * x_coordinates,
                                         double * y_coordinates, unsigned num_cells,
                                         unsigned * num_interpolated_cells,
                                         struct interpolation_method_data_request ** data_request );

static void
enddef_interpolation_method_conserv ( struct interpolation_method ** method );

static void
get_source_exchange_data_interpolation_method_conserv ( struct interpolation_method ** method,
                                                        struct interpolation_method_data_request *** data_request );

static void
delete_interpolation_method_conserv ( struct interpolation_method * method );

static struct global_search *
get_global_search ( struct interpolation_method * method );

static void 
recv_callback_weights ( struct communicator * comm, struct comm_message message,
                        void * user_data );

static void
recv_callback_accepts ( struct communicator * comm, struct comm_message message,
                        void * user_data );

static void
set_finish_callback ( struct interpolation_method * method,
                      void (*callback)(void * user_data),
                      void * user_data);

// -----------------------------------------------------------------------------

static struct interpolation_method_vtable
interpolation_method_conserv_vtable = {do_search_interpolation_method_conserv,
                                       enddef_interpolation_method_conserv,
                                       get_source_exchange_data_interpolation_method_conserv,
                                       delete_interpolation_method_conserv,
                                       get_global_search,
                                       set_finish_callback};

struct interpolation_method_conserv_tags {
  unsigned header1_exchange;
  unsigned header2_exchange;
  unsigned global_id_exchange;
  unsigned weights_exchange;
  unsigned accepts_exchange;
};

struct interpolation_method_conserv {
  struct interpolation_method_vtable * vtable;
  void (*finish_callback)(void * user_data);
  void * finish_user_data;
  struct global_search * search;
  struct coupling_field * field;
  unsigned points_idx;
  struct interpolation_method_data_request ** data_request;
  enum interpolation_method_conserv_mask_handing mask_handling;
  struct interpolation_method_conserv_tags tags;
};

/**
 * Data structure that is used to pass data from the routine
 * do_search_interpolation_method_conserv to do_search_continue_conserv.
 * (do_search_continue_conserv is the callback routine passed to
 *  exchange_results_init)
 */

struct weight_provenance {
  int rank_list_index;
  int target_cell_id;
  int master_rank;
  int nbr_servant_ranks;
  int * servant_ranks;
  int nbr_weights;
  int * source_cell_id;
  int * source_cell_rank;
  double * weight;
};

// -----------------------------------------------------------------------------

static void generate_tag_string ( char * buf, size_t buffer_size,
                                  char const * tag_base_str,
                                  char const * source_domain_name,
                                  char const * target_domain_name,
                                  char const * field_name,
                                  int points_idx,
                                  int unique_interpolation_method_id,
                                  char const * tag_str) {

  int ret_val;
  ret_val = snprintf ( buf, buffer_size, "%s%s%s%s%d%d%s", tag_base_str,
                       source_domain_name, target_domain_name, field_name,
                       points_idx, unique_interpolation_method_id, tag_str);

  if ( ret_val < 0 || ret_val >= buffer_size )
    abort_message ( "ERROR(generate_tag_string): truncation", __FILE__, __LINE__ );
}

// -----------------------------------------------------------------------------

static void
generate_interpolation_method_conserv_tag ( struct interpolation_method_conserv * method ) {

  char const * str_base_str           = "interpolation method conserv";
  char const * str_header1_exchange   = "header1 exchange";
  char const * str_header2_exchange   = "header2 exchange";
  char const * str_global_id_exchange = "global id exchange";
  char const * str_weights_exchange   = "weights exchange";
  char const * str_accepts_exchange   = "accepts exchange";

  struct global_search * search;

  search = get_global_search((struct interpolation_method *)method);

  struct communicator * comm;

  comm = get_communicator(search);

  char const * source_domain_name;
  char const * target_domain_name;

  source_domain_name = get_local_domain_name(search);
  target_domain_name = get_remote_domain_name(search);

  char const * field_name;

  field_name = method->field->name;

  unsigned max_tag_strlen;

  max_tag_strlen = strlen(str_global_id_exchange);

  unsigned max_str_buf_size;

  max_str_buf_size = max_tag_strlen + strlen(str_base_str) +
    strlen(source_domain_name) +
    strlen(target_domain_name) +
    strlen(field_name) + 10 + 10 + 1; // (+ 10) for points_idx
    // (+ 10) for unique_method_id
    // (+ 1)  for '\0'

   char * str_buf;

   str_buf = malloc(max_str_buf_size * sizeof(*str_buf));

   generate_tag_string ( str_buf, max_str_buf_size, str_base_str, source_domain_name,
                         target_domain_name, field_name, method->points_idx,
                         get_unique_id_interpolation_method((struct interpolation_method *)method),
                         str_header1_exchange );

   method->tags.header1_exchange = get_unique_comm_tag(comm, str_buf);

   generate_tag_string ( str_buf, max_str_buf_size, str_base_str, source_domain_name,
                         target_domain_name, field_name, method->points_idx,
                         get_unique_id_interpolation_method((struct interpolation_method *)method),
                         str_header2_exchange );

   method->tags.header2_exchange = get_unique_comm_tag(comm, str_buf);

   generate_tag_string ( str_buf, max_str_buf_size, str_base_str, source_domain_name,
                         target_domain_name, field_name, method->points_idx,
                         get_unique_id_interpolation_method((struct interpolation_method *)method),
                         str_global_id_exchange );

   method->tags.global_id_exchange = get_unique_comm_tag(comm, str_buf);

   generate_tag_string ( str_buf, max_str_buf_size, str_base_str, source_domain_name,
                         target_domain_name, field_name, method->points_idx,
                         get_unique_id_interpolation_method((struct interpolation_method *)method),
                         str_weights_exchange );

   method->tags.weights_exchange = get_unique_comm_tag(comm, str_buf);

   generate_tag_string ( str_buf, max_str_buf_size, str_base_str, source_domain_name,
                         target_domain_name, field_name, method->points_idx,
                         get_unique_id_interpolation_method((struct interpolation_method *)method),
                         str_accepts_exchange );

   method->tags.accepts_exchange = get_unique_comm_tag(comm, str_buf);

   free(str_buf);
}

// -----------------------------------------------------------------------------

struct interpolation_method *
new_interpolation_method_conserv_mask ( struct global_search * search,
                                        struct coupling_field * field,
                                        unsigned points_idx,
                                        enum interpolation_method_conserv_mask_handing mask_handling ) {

  struct interpolation_method_conserv * method;

  method = malloc(1 * sizeof(*method));

  method->vtable = &interpolation_method_conserv_vtable;
  method->search = search;
  method->field = field;
  method->finish_callback = NULL;
  method->finish_user_data = NULL;
  method->mask_handling = mask_handling;
  method->points_idx = points_idx;

  init_interpolation_method((struct interpolation_method *)method, search);

  generate_interpolation_method_conserv_tag(method);

  // ensure that field has the right cell data

  if (get_num_pointsets(*field) == 0)
    abort_message ("ERROR: field does have data.", __FILE__, __LINE__);
  if (field->points[0][points_idx]->location != CELL)
    abort_message ("ERROR: data of field have wrong location type"
                   "(needs to be CELL).", __FILE__, __LINE__);

  return (struct interpolation_method *)method;
}

// -----------------------------------------------------------------------------

struct interpolation_method *
new_interpolation_method_conserv ( struct global_search * search,
                                   struct coupling_field * field,
                                   unsigned points_idx ) {

  return new_interpolation_method_conserv_mask(search, field, points_idx, CONSERV_IGNORE);
}

// -----------------------------------------------------------------------------

int index_location ( unsigned len, unsigned * list, unsigned list_req ) {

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

// -----------------------------------------------------------------------------

static int insertion_sort_int ( int element, int * a, unsigned * curr_length ) {

  unsigned i, j;

  if (*curr_length > 0) {

    for (i = 0; i < *curr_length; ++i)
      if (a[i] >= element) break;

    // if the element is already in the array
    if ((i != *curr_length) && (a[i] == element)) return i;

    // copy new element into array and move bigger elements one position up
    for (j = *curr_length; j > i; --j) {

      a[j] = a[j-1];
    }

    a[i] = element;

    // increase array length indicator
    ++(*curr_length);

    return i;

  } else {

    a[0] = element;
    *curr_length = 1;
    return 0;
  }
}

// -----------------------------------------------------------------------------

/** reorders the arrays global_ids, x_coordinates and y_coordinates such
  * that the cells specified in the put_to_front array are at the
  * beginning of the three arrays
  */

static
void reorder_cells ( int * global_ids, double * x_coordinates, double * y_coordinates,
                     int * put_to_front, unsigned num_cells, unsigned num_cells_to_front ) {

  unsigned i, j;

  for (i = 0; i < num_cells_to_front; ++i) {

    if (!put_to_front[i]) {

      // find a cell to replace the current one
      for (j = i + 1;!put_to_front[j];++j);

      double temp_x, temp_y;
      int temp_id, temp_put_to_front;

      if ( x_coordinates != NULL )
        temp_x = x_coordinates[i], x_coordinates[i] = x_coordinates[j], x_coordinates[j] = temp_x;
      if ( y_coordinates != NULL )
        temp_y = y_coordinates[i], y_coordinates[i] = y_coordinates[j], y_coordinates[j] = temp_y;

      temp_id = global_ids[i], global_ids[i] = global_ids[j], global_ids[j] = temp_id;
      temp_put_to_front = put_to_front[i], put_to_front[i] = put_to_front[j], put_to_front[j] = temp_put_to_front;
    }
  }
}



// -----------------------------------------------------------------------------

/** reorders the arrays weight_provenance[n].source_cell_id,  weight_provenance[n].weight
  * and SourceCell with increasing order of weight_provenance[n].source_cell_id.
  *
  */

static
void reorder_source_cells ( unsigned nSourceCells, struct grid_cell * SourceCell,
                            struct weight_provenance * weight_provenance ) {

  int n;

  unsigned * index;
  int * new_list;
  int * new_rank;
  double * new_weight;

  struct grid_cell * new_SourceCell;

  new_list       = malloc ( nSourceCells * sizeof(*new_list) );
  new_weight     = malloc ( nSourceCells * sizeof(*new_weight) );
  new_rank       = malloc ( nSourceCells * sizeof(*new_rank) );
  new_SourceCell = malloc ( nSourceCells * sizeof(*new_SourceCell) );

  quicksort_index ( weight_provenance->source_cell_id, nSourceCells, new_list );

  for ( n = 0; n < nSourceCells; ++n ) {
    new_weight[n]     = weight_provenance->weight[new_list[n]];
    new_rank[n]       = weight_provenance->source_cell_rank[new_list[n]];
    new_SourceCell[n] = SourceCell[n];
  }

  memcpy ( weight_provenance->source_cell_rank, new_rank, nSourceCells * sizeof(*new_rank) );
  memcpy ( weight_provenance->weight, new_weight, nSourceCells * sizeof(*new_weight) );
  memcpy ( SourceCell, new_SourceCell, nSourceCells * sizeof(*SourceCell) );

  free(new_list);
  free(new_weight);
  free(new_rank);
  free(new_SourceCell);
  
}


// -----------------------------------------------------------------------------

struct search_data_conserv {

  struct interpolation_method ** method_stack;
  struct interpolation_plan_element ** plan_stack;

  int * global_ids;                              //!< global ids of target cells that are to be
                                                 //!< interpolated by the local process
  double * x_coordinates;                        //!< x (center) coordinates of the target cells
  double * y_coordinates;                        //!< y (center) coordinates of the target cells
  unsigned num_cells;                            //!< number of target cells
  unsigned * num_interpolated_cells;             //!< number of cells that are interpolated by
                                                 //!< the conservative reampping interpolation method (this is
                                                 //!< determined in \ref do_search_continue_conserv 
                                                 //!< ( \ref remove_cells ))

  struct dep_list * compact_tgt_to_src;          //!< dependency list containing the source to
                                                 //!< target cell relations
  unsigned * tgt_to_subdomain;                   //!< mapping of the target cells to local
                                                 //!< subdomain, which is able to interpolate
                                                 //!< the cell
  enum masked * masked;                          //!< are the associated source cells for each
                                                 //!< target cells mask
  unsigned num_weights_messages_to_receive;       //!< number of open message for source cell exchange
  unsigned num_accepts_messages_to_receive;       //!< number of open message for rejected target cells

  struct weight_provenance * weight_provenance;  //!< weights and metadata calculated based on intersections
};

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
 * @param[in] data                     basic search data (see \ref search_data_conserv)
 */
static void
remove_cells ( unsigned num_cells_to_be_removed, int * global_ids_to_be_removed,
               struct search_data_conserv * data ) {

  unsigned i, j;

  if (num_cells_to_be_removed > 0) {

    unsigned new_num_cells, new_num_src_indices, new_num_interpolated_cells;

    unsigned * new_compact_tgt_to_src_deps;
    unsigned new_num_tgt_to_src_deps = 0;;
    unsigned * new_num_src_per_tgt;

    new_compact_tgt_to_src_deps = malloc(get_total_num_dependencies(*(data->compact_tgt_to_src)) *
                                         sizeof(*new_compact_tgt_to_src_deps));
    new_num_src_per_tgt = malloc(data->num_cells * sizeof(*new_num_src_per_tgt));
   
    new_num_interpolated_cells = *(data->num_interpolated_cells);

    // remove cells, which are interpolated by other source processes
    for (i = 0, new_num_cells = 0, new_num_src_indices = 0;
         i < data->num_cells; ++i) {

      for (j = 0; j < num_cells_to_be_removed; ++j)
        if (global_ids_to_be_removed[j] == data->global_ids[i])
          break;

      // if the current cell is not to be removed
      if (j >= num_cells_to_be_removed) {

        // if no cells have been removed yet -> the order in the arrays global_ids
        // x_coordinates and y_coordinates is still correct to this point
        if (i != new_num_cells) {

          data->global_ids[new_num_cells] = data->global_ids[i];
          if ( data->x_coordinates != NULL )
            data->x_coordinates[new_num_cells] = data->x_coordinates[i];
          if ( data->y_coordinates != NULL )
            data->y_coordinates[new_num_cells] = data->y_coordinates[i];

          // only for cells that can be interpolated the target to subdomain
          // information is available
          if (i < *(data->num_interpolated_cells))
            data->tgt_to_subdomain[new_num_cells] = data->tgt_to_subdomain[i];
        }

        // copy the target to source cell dependencies for the current target cell
        if (i < *(data->num_interpolated_cells)) {
          memcpy(new_compact_tgt_to_src_deps + new_num_tgt_to_src_deps,
                 get_dependencies_of_element(*(data->compact_tgt_to_src),i),
                 data->compact_tgt_to_src->num_deps_per_element[i] *
                 sizeof(*new_compact_tgt_to_src_deps));
          new_num_tgt_to_src_deps += data->compact_tgt_to_src->num_deps_per_element[i];
          new_num_src_per_tgt[new_num_cells] =
            data->compact_tgt_to_src->num_deps_per_element[i];
        }
        ++new_num_cells;

        // if a cell is to be removed that could be interpolated by
        // this process

      } else if (i < *(data->num_interpolated_cells))
        --new_num_interpolated_cells;
    }

    // write back the data that was reduced by the cells that are interpolated by
    // another source process
    *(data->num_interpolated_cells) = new_num_interpolated_cells;
    data->num_cells = new_num_cells;
    data->tgt_to_subdomain = realloc(data->tgt_to_subdomain,
                                     new_num_interpolated_cells *
                                     sizeof(*(data->tgt_to_subdomain)));
    free_dep_list(data->compact_tgt_to_src);
    new_num_src_per_tgt = realloc(new_num_src_per_tgt, new_num_interpolated_cells *
                                  sizeof(*new_num_src_per_tgt));
    new_compact_tgt_to_src_deps = realloc(new_compact_tgt_to_src_deps,
                                          new_num_tgt_to_src_deps *
                                          sizeof(*new_compact_tgt_to_src_deps));
    set_dependencies(data->compact_tgt_to_src, new_num_interpolated_cells,
                     new_num_src_per_tgt, new_compact_tgt_to_src_deps);
  }
}

// -----------------------------------------------------------------------------

/**
 * Check for source cells that are required for the interpolation, which are located on
 * other source processes or on another local subdomain (which the target cell is
 * not assigned to).
 *
 * @param[out] remote_cells               global ids of source cells, required for
 *                                        the interpolation, that are located on
 *                                        remote source domains
 * @param[out] num_remote_cells           number of cells in remote_cells
 * @param[out] other_subdomain_cells      global ids of source cells, required for the
 *                                        interpolation, that are located on a local
 *                                        subdomain which is not the one the respective
 *                                        target cell is assigned to (the global ids
 *                                        are sorted)
 * @param[out] num_other_subdomain_cells  number of cells in other_subdomain_cells
 * @param[in]  data                       basic search data (see \ref search_data_conserv)
 */
static void
check_for_remote_cells ( int ** remote_cells, unsigned * num_remote_cells,
                         int ** other_subdomain_cells,
                         unsigned * num_other_subdomain_cells,
                         struct search_data_conserv * data ) {

  struct interpolation_method_conserv * method_conserv;

  method_conserv = (struct interpolation_method_conserv*)(data->method_stack[0]);

  unsigned remote_cells_size = 0;
  unsigned other_subdomain_cells_size = 0;
  int comm_rank;
  unsigned i, k;

  comm_rank = get_comm_rank(*get_domain_comm(method_conserv->field->domain));

  struct weight_provenance * weight_provenance = data->weight_provenance;

  for ( i = 0; i < *(data->num_interpolated_cells); ++i ) {

    // these are required for the interpolation but the natives are
    // located on a different process, therefore they are marked here.

    unsigned const * src_cells;
    int const * global_src_ids;
    int in_place;

    src_cells = get_dependencies_of_element(*(data->compact_tgt_to_src), i);
    global_src_ids = get_global_ids ( method_conserv->field->domain,
                                      data->tgt_to_subdomain[i], CELL);

    for  ( k = 0; k < data->compact_tgt_to_src->num_deps_per_element[i]; ++k ) {
 
      if ( weight_provenance[i].source_cell_rank[k] != comm_rank ) {

        // remote cells

        ENSURE_ARRAY_SIZE ( *remote_cells, remote_cells_size,
                            *num_remote_cells+1 );

        in_place = insertion_sort_int ( global_src_ids[weight_provenance[i].source_cell_id[k]],
                                        *remote_cells, num_remote_cells );

        // cells in other subdomains
        // Rene: what is the appropriate condition for that

      } else {

        ENSURE_ARRAY_SIZE(*other_subdomain_cells, other_subdomain_cells_size,
                          *num_other_subdomain_cells+1);

        in_place = insertion_sort_int ( global_src_ids[weight_provenance[i].source_cell_id[k]],
                                        *other_subdomain_cells, num_other_subdomain_cells );
      }
    }
  }
}

// -----------------------------------------------------------------------------

/**
 * Gets the subdomain indices and the local indices of source cells that are
 * located on local subdomains, which are not the subdomains the target cells
 * are assigned to.
 *
 * @param[in]  other_subdomain_cells            global ids of source cells, required for
 *                                              the interpolation, that are located on a
 *                                              local subdomain which is not the one the
 *                                              respective target cell is assigned to
 * @param[in]  num_other_subdomain_cells        number of cells in other_subdomain_cells
 * @param[out] other_subdomain_indices          subdomain indices for the cells listed in
 *                                              other_subdomain_cells
 * @param[out] other_subdomain_cells_local_ids  local ids of the cells listed in
 *                                              other_subdomain_cells
 * @param[in]  domain                           the local domain
 */
static void
get_subdomain_indices ( int * other_subdomain_cells, unsigned num_other_subdomain_cells,
                        unsigned * other_subdomain_indices,
                        unsigned * other_subdomain_cells_local_ids,
                        struct domain * domain ) {

  unsigned i, j, k;

  if (num_other_subdomain_cells != 0) {

    unsigned num_subdomains;
    num_subdomains = get_num_subdomains(domain);

    unsigned * matching_ids_idx;
    unsigned num_matching_ids;
    unsigned * temp_local_ids;
    unsigned num_open_other_subdomain_cells;

    num_open_other_subdomain_cells = num_other_subdomain_cells;

    matching_ids_idx = malloc ( num_other_subdomain_cells * sizeof(*matching_ids_idx) );
    temp_local_ids   = malloc ( num_other_subdomain_cells * sizeof(*temp_local_ids) );

    // set subdomain index to not-found
    for (i = 0; i < num_other_subdomain_cells; ++i)
      other_subdomain_indices[i] = -1;

    for (i = 0; i < num_subdomains; ++i) {

      // search in the current subdomains for the cells in the open list
      // (it is ensured that other_subdomain_cells (computed by
      //  check_for_remote_cells) is sorted)

      match_global_ids ( domain, i, CELL, other_subdomain_cells,
                         num_open_other_subdomain_cells, NULL, matching_ids_idx,
                         &num_matching_ids, temp_local_ids, 0 );

      // set the subdomain index and the local index for the cells that
      // where found in the current domain
      for (j = 0; j < num_matching_ids; ++j) {
        other_subdomain_indices[matching_ids_idx[j]] = i;
        other_subdomain_cells_local_ids[matching_ids_idx[j]] = temp_local_ids[j];
      }

      // reduce the number of open cells by the number of found cells
      num_open_other_subdomain_cells -= num_matching_ids;

      if (num_open_other_subdomain_cells == 0)
        break;

      // put all not yet found cells to the beginning of the lists
      // (the algorithm ensures that the not yet found global ids
      // stay in a sorted order)
      for (j = 0, k = 0; j < num_open_other_subdomain_cells; ++j) {

        // if the current cell was not yet found
        if (other_subdomain_indices[j] == (unsigned)-1)
          continue;

        if (k < j) k = j + 1;

        // search for the next cell that was not yet found
        while (k < num_other_subdomain_cells &&
               other_subdomain_indices[k] != (unsigned)-1) ++k;

        SWAP(other_subdomain_cells[j], other_subdomain_cells[k]);
        SWAP(other_subdomain_indices[j], other_subdomain_indices[k]);
        SWAP(other_subdomain_cells_local_ids[j],
             other_subdomain_cells_local_ids[k]);
      }
    }
    free(temp_local_ids);
    free(matching_ids_idx);
  }
}

// -----------------------------------------------------------------------------

/**
 * generates the interpolation_plan_element based on the collected search data
 *
 * @param[in]  data                             basic search data (see \ref search_data_conserv)
 * @param[in]  remote_cells                     global ids of source cells, required for
 *                                              the interpolation, that are located on
 *                                              remote source domains
 * @param[out] remote_cell_ranks                ranks for the cells listed in
 *                                              remote_cells
 * @param[in]  num_remote_cells                 number of remote cells listed in
 *                                              remote_cells
 * @param[in]  other_subdomain_cells            global ids of source cells, required for
 *                                              the interpolation, that are located on a
 *                                              local subdomain which is not the one the
 *                                              respective target cell is assigned to
 * @param[in]  other_subdomain_indices          subdomain indices for the cells listed in
 *                                              other_subdomain_cells
 * @param[in]  other_subdomain_cells_local_ids  local ids of the cells listed in
 *                                              other_subdomain_cells
 * @param[in]  num_other_subdomain_cells        number of cells in other_subdomain_cells
 */

static struct interpolation_plan_element *
generate_interpolation_plan_conserv ( struct search_data_conserv * data,
                                      int * remote_cells, int * remote_cell_ranks,
                                      unsigned num_remote_cells,
                                      int * other_subdomain_cells,
                                      unsigned * other_subdomain_indices,
                                      unsigned * other_subdomain_cells_local_ids,
                                      unsigned num_other_subdomain_cells ) {

  if (*(data->num_interpolated_cells) == 0) return NULL;

  struct domain * domain;
  unsigned points_idx;
  domain = ((struct interpolation_method_conserv*)(data->method_stack[0]))->field->domain;
  points_idx = ((struct interpolation_method_conserv*)(data->method_stack[0]))->points_idx;

  unsigned i, j, n;

  unsigned num_tgt_to_src_deps;
  unsigned * src_indices;
  unsigned * num_src_per_tgt;
  double * weights;
  unsigned num_src_indices;

  num_tgt_to_src_deps = get_total_num_dependencies(*(data->compact_tgt_to_src));

  src_indices = malloc(3 * num_tgt_to_src_deps * sizeof(*src_indices));
  num_src_per_tgt = malloc(*(data->num_interpolated_cells) * sizeof(*num_src_per_tgt));
  memcpy(num_src_per_tgt, data->compact_tgt_to_src->num_deps_per_element,
         *(data->num_interpolated_cells) * sizeof(*num_src_per_tgt));
  weights = malloc(num_tgt_to_src_deps * sizeof(*weights));

  int rank, comm_rank;
  comm_rank = get_comm_rank(*get_domain_comm(domain));

  // loop over all target cells that can be interpolated by this process

  struct weight_provenance *weight_provenance;
  data->weight_provenance = weight_provenance;

  for ( n = 0, num_src_indices = 0; n < *(data->num_interpolated_cells); ++n ) {

    unsigned const * src_cells;
    int const * global_src_ids;

    src_cells = get_dependencies_of_element(*(data->compact_tgt_to_src), i);
    global_src_ids = get_global_ids(domain, data->tgt_to_subdomain[n], CELL);

    // store requests to other source processes if necessary
    for ( i = 0; i < num_src_per_tgt[n]; ++i ) {
 
      if ( weight_provenance[n].source_cell_rank[i] != comm_rank ) {

        // source cell weights come from a remote rank

        src_indices[3*num_src_indices+0] = 0;
        src_indices[3*num_src_indices+1] = points_idx;
        src_indices[3*num_src_indices+2] = weight_provenance[n].source_cell_id[i];
        // remote_cell_ranks is filled here and returned
        remote_cell_ranks[j] = weight_provenance[n].source_cell_rank[i];

      } else {

        j = 0;
        while ( other_subdomain_cells[j] != global_src_ids[weight_provenance[n].source_cell_id[i]] ) ++j;

        // source cell data are on a local rank but on another subdomain
        src_indices[3*num_src_indices+0] = other_subdomain_indices[j] + 1;
        src_indices[3*num_src_indices+1] = points_idx;
        src_indices[3*num_src_indices+2] = other_subdomain_cells_local_ids[j];

        if ( j == num_other_subdomain_cells ) {
          // we have the source cell data in our own subdomain
          src_indices[3*num_src_indices+0] = data->tgt_to_subdomain[n] + 1; // source subdomain ID + 1
          src_indices[3*num_src_indices+1] = points_idx;
          src_indices[3*num_src_indices+2] = weight_provenance[n].source_cell_id[i]; // local source cell ID 
        }

      }

      weights[num_src_indices] = weight_provenance[n].weight[i];

      num_src_indices++;
    }
  }

  unsigned num_pointsets;

  num_pointsets =
    get_num_pointsets(*(((struct interpolation_method_conserv*)(data->method_stack[0]))->field));

  unsigned * num_remote_cells_;

  num_remote_cells_ = calloc(num_pointsets, sizeof(*num_remote_cells_));
  num_remote_cells_[points_idx] = num_remote_cells;

  // generate a plan to execute the interpolation
  struct interpolation_plan_element * plan;

  plan = malloc(1 * sizeof(*plan));

  init_interpolation_plan_element_wpointsum ( plan, *(data->num_interpolated_cells),
                                              src_indices, num_src_per_tgt, weights,
                                              &num_remote_cells, num_pointsets );

  free(num_remote_cells_);
  free(num_src_per_tgt);
  free(src_indices);
  free(weights);

  return plan;
}

// -----------------------------------------------------------------------------

/**
 * checks for masked source cells in the search results
 *
 * @param[out] is_masked  contains for each target cell information
 *                        on masked source cells
 * @param[in]  tgt_to_src contains for each target cell the associated
 *                        source cells
 * @param[in]  mask       source cells mask
 */
static void check_mask ( enum masked * is_masked, struct dep_list tgt_to_src,
                         struct mask * mask ) {

   unsigned i, j;

   unsigned num_tgt_cells = tgt_to_src.num_elements;

   for (i = 0; i < num_tgt_cells; ++i) {
      if (tgt_to_src.num_deps_per_element[i] > 0) {

         unsigned num_source_cells;
         unsigned const * source_cells;

         num_source_cells = tgt_to_src.num_deps_per_element[i];
         source_cells = get_dependencies_of_element(tgt_to_src, i);

         unsigned num_masked_cells = 0;

         for (j = 0; j < num_source_cells; ++j)
            if (mask->mask[source_cells[j]])
               ++num_masked_cells;

         if (num_masked_cells) {
            if (num_masked_cells == num_source_cells)
               is_masked[i] = MASKED;
            else
               is_masked[i] = PARTIAL_MASKED;
         }
      }
   }
}

// -----------------------------------------------------------------------------

/**
 * compresses the search results into a single dependency list and an array containing
 * a matching between found target cells and an associated local subdomain
 *
 * @param[out] compact_tgt_to_src      dependency list containing for each target cell,
 *                                     which can be interpolated by this domain, the
 *                                     associated source cells
 * @param[out] tgt_to_subdomain        array containing for each target the local
 *                                     subdomain that contains the source cells used
 *                                     to interpolate it
 * @param[out] num_interpolated_cells  number of target cells that can be interpolated
 *                                     by the local domain
 * @param[in]  num_tgt_cells           number of target cells
 * @param[in]  tgt_to_src              array of dependency lists of size num_subdomains
 *                                     containing for each target cell the associated
 *                                     source cells
 * @param[in]  num_subdomains          number of subdomains in the local domain
 * @param[in]  is_masked               containing for each target cell whether its
 *                                     associated source cells are masked
 * @param[in]  mask_handling           how to handle target cells whose associated
 *                                     source cellss are masked
 * @param[in]  mask                    mask that is to be used in case mask_handling == CONSERV_PARTIAL
 * @param[in]  points_idx              which cell set of the domain is to be used for
 *                                     the interpolation
 */

 static void
 compact_search_results ( struct dep_list * compact_tgt_to_src,
                          unsigned * tgt_to_subdomain, unsigned * num_interpolated_cells,
                          unsigned num_tgt_cells, struct dep_list * tgt_to_src,
                          unsigned num_subdomains,
                          enum masked * is_masked,
                          enum interpolation_method_conserv_mask_handing mask_handling,
                          struct mask *** mask, unsigned points_idx ) {

   unsigned i, j, k;

   // contains for each interpolated target cell the local source
   // indices (independent of the subdomain index)
   unsigned * compact_tgt_to_src_deps = NULL;
   unsigned compact_tgt_to_src_deps_array_size = 0;
   unsigned num_compact_tgt_to_src_deps = 0;
   unsigned * num_src_per_tgt;

   num_src_per_tgt = malloc(num_tgt_cells * sizeof(*num_src_per_tgt));

   *num_interpolated_cells = 0;

   // collects the search results for all target cells and prepare them to be
   // stored in a more compact data format
   for (i = 0; i < num_tgt_cells; ++i) {
      for (j = 0; j < num_subdomains; ++j) {
         if (tgt_to_src[j].num_deps_per_element[i] > 0) {
            if (mask_handling == CONSERV_IGNORE || !is_masked[i]) {

               unsigned const * curr_deps;

               curr_deps = get_dependencies_of_element(tgt_to_src[j], i);

               ENSURE_ARRAY_SIZE(compact_tgt_to_src_deps,
                                 compact_tgt_to_src_deps_array_size,
                                 num_compact_tgt_to_src_deps +
                                 tgt_to_src[j].num_deps_per_element[i]);

               memcpy(compact_tgt_to_src_deps+num_compact_tgt_to_src_deps,
                      curr_deps, tgt_to_src[j].num_deps_per_element[i] *
                      sizeof(*compact_tgt_to_src_deps));

               num_compact_tgt_to_src_deps += tgt_to_src[j].num_deps_per_element[i];
               num_src_per_tgt[*num_interpolated_cells] = tgt_to_src[j].num_deps_per_element[i];

               tgt_to_subdomain[*num_interpolated_cells] = j;

               ++*num_interpolated_cells;

               break;

            } else if ( is_masked[i] == PARTIAL_MASKED &&
                        mask_handling == CONSERV_PARTIAL ) {

               unsigned const * curr_deps;

               curr_deps = get_dependencies_of_element(tgt_to_src[j], i);

               ENSURE_ARRAY_SIZE(compact_tgt_to_src_deps,
                                 compact_tgt_to_src_deps_array_size,
                                 num_compact_tgt_to_src_deps +
                                 tgt_to_src[j].num_deps_per_element[i]);

               unsigned num_unmasked_source_cells = 0;

               for (k = 0; k < tgt_to_src[j].num_deps_per_element[i]; ++k)
                  if (!mask[j][points_idx]->mask[curr_deps[k]])
                     compact_tgt_to_src_deps[num_compact_tgt_to_src_deps+
                                             num_unmasked_source_cells++] = curr_deps[k];

               num_compact_tgt_to_src_deps += num_unmasked_source_cells;
               num_src_per_tgt[*num_interpolated_cells] = num_unmasked_source_cells;

               tgt_to_subdomain[*num_interpolated_cells] = j;

               ++*num_interpolated_cells;

               break;
            }
         }
      }
   }

   // if not all cells can be interpolated
   if (*num_interpolated_cells != num_tgt_cells)
      num_src_per_tgt = realloc(num_src_per_tgt, *num_interpolated_cells * sizeof(*num_src_per_tgt));


   // store search results in a more compact data format
   compact_tgt_to_src_deps = realloc(compact_tgt_to_src_deps,
                                     num_compact_tgt_to_src_deps *
                                     sizeof(*compact_tgt_to_src_deps));
         
   set_dependencies(compact_tgt_to_src, *num_interpolated_cells,
                    num_src_per_tgt, compact_tgt_to_src_deps);
}

// -----------------------------------------------------------------------------

/**
 * finalising the search for conservative remapping
 *
 * call remove, reorder, generate plan, generate data request,
 * call next method, set_finish_callback
 *
 * in addition it could do the weight correction as well
 *
 */

static void do_search_final_conserv ( struct search_data_conserv * data ) {

  unsigned  i, j, n;

  struct interpolation_method_conserv * method_conserv;

  method_conserv = (struct interpolation_method_conserv*)(data->method_stack[0]);

  unsigned num_subdomains = get_num_subdomains(method_conserv->field->domain);

  struct dep_list * tgt_to_src;

  tgt_to_src = malloc(num_subdomains * sizeof(*tgt_to_src));

  // if not all cells can be interpolated

  unsigned *num_interpolated_cells = data->num_interpolated_cells;
  unsigned num_cells = data->num_cells;

  enum masked * is_masked;
  is_masked = calloc(num_cells, sizeof(*(is_masked)));

  if (*num_interpolated_cells != num_cells) {

    int * cell_can_be_interpolated;
    cell_can_be_interpolated = calloc(num_cells, sizeof(*cell_can_be_interpolated));

    // Rene: the criteria for cell_can_be_interpolated needs to be revised, still old code here
    //
    // The task here is that masters need to flag cells which cannot be handled either because
    // the sum of weights is less than 1.0 +- tol or because of masked source cells.
    //
    // Note that masks of source cells are not yet communicated to the master nor are they stored.

    for (i = 0; i < num_cells && !cell_can_be_interpolated[i]; ++i)
      for (j = 0; j < num_subdomains; ++j)
        if (tgt_to_src[j].num_deps_per_element[i] > 0 &&
            ((method_conserv->mask_handling == CONSERV_IGNORE) ||
             (!is_masked[i]) ||
             ((is_masked[i] == PARTIAL_MASKED) &&
              (method_conserv->mask_handling == CONSERV_PARTIAL))))
          { cell_can_be_interpolated[i] = 1 == 1; break; }

    // reorder global_ids, x_coordinates and y_coordinates such that the interpolated
    // cells are at the beginning of the array, while keeping the order of the
    // cells that can be interpolated intact

    reorder_cells ( data->global_ids, data->x_coordinates, data->y_coordinates,
                    cell_can_be_interpolated, num_cells, *num_interpolated_cells );

    free(cell_can_be_interpolated);
  }

  // Rene: in case next Interpolation is NULL, signal that everything is ready

  // Rene: interpolation_method_avg: see finish_callback for NULL

  free(is_masked);

  // if not all cells can be interpolated
  if (*num_interpolated_cells != num_cells)
    data->tgt_to_subdomain = realloc(data->tgt_to_subdomain, *num_interpolated_cells * sizeof(*(data->tgt_to_subdomain)));

  // cleanup
  for (i = 0; i < num_subdomains; ++i)
    free_dep_list(tgt_to_src+i);
  free(tgt_to_src);

  //--------------------------------------------------------------------
  // Check for source cells required for the interpolation that are not
  // in the subdomain, which the target cells are assigned to. (can be
  // on another local subdomain or on a remote source domain)
  //--------------------------------------------------------------------

  int * remote_cells = NULL;
  unsigned num_remote_cells = 0;
  int * other_subdomain_cells = NULL;
  unsigned num_other_subdomain_cells = 0;

  check_for_remote_cells ( &remote_cells, &num_remote_cells,
                           &other_subdomain_cells, &num_other_subdomain_cells,
                           data );

  // Rene: revise

  unsigned * other_subdomain_indices;
  unsigned * other_subdomain_cells_local_ids;

  other_subdomain_indices         = malloc(num_other_subdomain_cells * sizeof(*other_subdomain_indices));
  other_subdomain_cells_local_ids = malloc(num_other_subdomain_cells * sizeof(*other_subdomain_cells_local_ids));

  //------------------------------------------------------------------
  // get the subdomain indices and local indices for all source cells
  // in other_subdomain_cells
  //------------------------------------------------------------------

  // Rene: not needed, provided that the list does not contain any halo cells. True statement?

  get_subdomain_indices ( other_subdomain_cells, num_other_subdomain_cells,
                          other_subdomain_indices, other_subdomain_cells_local_ids,
                          method_conserv->field->domain );

  int * remote_cell_ranks;

  if (num_remote_cells > 0)
    remote_cell_ranks = malloc(num_remote_cells * sizeof(*remote_cell_ranks));
  else
    remote_cell_ranks = NULL;

  // normalize the partial areas (weights) of the intersections with the target area
  // in other words: minimise the error and take care that the sum of weights is as
  // close as possible to 1.0

  for ( n = 0; n < data->num_cells; ++n )
    correct_weights ( data->weight_provenance[n].nbr_weights, data->weight_provenance[n].weight );

  //----------------------------------------------------------
  // generate a interpolation plan based on the collected data
  //----------------------------------------------------------

  data->plan_stack[0] = generate_interpolation_plan_conserv ( data, remote_cells,
                                                              remote_cell_ranks,
                                                              num_remote_cells,
                                                              other_subdomain_cells,
                                                              other_subdomain_indices,
                                                              other_subdomain_cells_local_ids,
                                                              num_other_subdomain_cells );

  // advance interpolation plan stack if an interpolation plan was generated

  if (data->plan_stack[0] != NULL) data->plan_stack++;

  // cleanup

  free(other_subdomain_cells);
  free(other_subdomain_indices);
  free(other_subdomain_cells_local_ids);

  unsigned num_pointsets;
  unsigned points_idx;

  points_idx = method_conserv->points_idx;

  num_pointsets = get_num_pointsets(*(method_conserv->field));
 
  // structure of data_request is given and cannot be modified

  method_conserv->data_request[0] = malloc(num_pointsets *
                                           sizeof(*(method_conserv->data_request[0])));

  method_conserv->data_request[0][points_idx].num_values = num_remote_cells;
  method_conserv->data_request[0][points_idx].global_ids = remote_cells;
  method_conserv->data_request[0][points_idx].ranks = remote_cell_ranks;

  for (i = 0; i < num_pointsets; ++i) {
    if (i != points_idx) {
      method_conserv->data_request[0][i].num_values = 0;
      method_conserv->data_request[0][i].global_ids = NULL;
      method_conserv->data_request[0][i].ranks = NULL;
    }
  }

  data->num_cells -= *(data->num_interpolated_cells);

  // call the do search interpolation_method for the next method

  if (data->method_stack[1] != NULL)
    data->method_stack[1]->vtable->do_search ( data->method_stack+1, data->plan_stack,
                                               data->global_ids+*(data->num_interpolated_cells),
                                               data->x_coordinates+*(data->num_interpolated_cells),
                                               data->y_coordinates+*(data->num_interpolated_cells),
                                               data->num_cells,data->num_interpolated_cells+1,
                                               method_conserv->data_request+1);

  free(data->tgt_to_subdomain);
  free_dep_list(data->compact_tgt_to_src);
  free(data->compact_tgt_to_src);
  free(data);

  if (method_conserv->finish_callback != NULL)
    method_conserv->finish_callback(method_conserv->finish_user_data);
}

// -----------------------------------------------------------------------------

static void
do_search_interpolation_method_conserv ( struct interpolation_method ** method,
                                         struct interpolation_plan_element ** plan_stack,
                                         int * global_ids, double * x_coordinates,
                                         double * y_coordinates, unsigned num_cells,
                                         unsigned * num_interpolated_cells,
                                         struct interpolation_method_data_request ** data_request ) {
  int rank;

  unsigned i, j, n, m;
  unsigned src_subdomain_idx;

  struct grid * grid;

  unsigned nSourceCells;
  unsigned nmaxSourceCells;
  unsigned initialisedSourceCells = 0;

  struct grid_cell *SourceCell;
  struct grid_cell  TargetCell;

  struct interpolation_method_conserv * method_conserv;
  method_conserv = (struct interpolation_method_conserv*)(method[0]);
  method_conserv->data_request = data_request;

  unsigned points_idx = method_conserv->points_idx;

  unsigned num_subdomains = get_num_subdomains(method_conserv->field->domain);

  struct weight_provenance *weight_provenance;
  weight_provenance = malloc ( num_cells * sizeof(*weight_provenance) );

  struct communicator * comm = get_communicator(method_conserv->search);

  unsigned comm_rank = get_comm_rank(*comm);

  // Loop over all target cells

  for ( n = 0; n < num_cells; ++n ) {

    weight_provenance[n].target_cell_id = global_ids[n];

    struct source_search_results const * source_target_relation =
      get_search_results_for_tgt_cell(method_conserv->search, global_ids[n]);

    // Build target cell

    grid = get_subdomain_grid ( *source_target_relation->tgt_domain, source_target_relation->tgt_subdomain_idx );

    if ( n == 0 ) init_grid_cell ( &TargetCell );

    get_grid_cell ( *grid, source_target_relation->local_tgt_cell_id, &TargetCell );

    // initialise the list of source cells

    nSourceCells = 0;

    for ( i = 0; i < num_subdomains; ++i )
      for ( j = 0; j < *source_target_relation->num_overlapping_src_cells_per_subdomain; ++j )
        nSourceCells += *source_target_relation->num_overlapping_src_cells_per_subdomain;

    ENSURE_ARRAY_SIZE ( SourceCell, nmaxSourceCells, nSourceCells );

    for ( i = initialisedSourceCells; i < nmaxSourceCells; ++i )
      init_grid_cell ( &SourceCell[i] );

    initialisedSourceCells = nmaxSourceCells;

    // allocate memory for weights and associated provenance data
    // probably we only have to store provenance info if we do not
    // stay local. If we are reaching the halo we allocated more
    // memory than needed. But doing this already here avoid some
    // additional costly checking in loops further down.

    weight_provenance[n].weight =
      malloc(nSourceCells * sizeof((*weight_provenance).weight));
    weight_provenance[n].source_cell_id =
      malloc(nSourceCells * sizeof((*weight_provenance).source_cell_id));
    weight_provenance[n].source_cell_rank =
      malloc(nSourceCells * sizeof((*weight_provenance).source_cell_rank));

    // set up prerequisites for communication among source processes
    //
    // check whether we are alone or if we have to share information
    // with other sources for this particular target cell.
    // in case we have to share information we have to determine
    // master and servants for each target cells 

    weight_provenance[n].master_rank       = comm_rank;
    weight_provenance[n].nbr_servant_ranks = 0;

    if ( source_target_relation->num_other_src_ranks > 0 ) {

      for ( i = 0; i < source_target_relation->num_other_src_ranks; ++i )
        weight_provenance[n].master_rank = 
          MIN(weight_provenance[n].master_rank,source_target_relation->other_src_ranks[i]);

      if ( comm_rank == weight_provenance[n].master_rank ) {
        weight_provenance[n].nbr_servant_ranks = source_target_relation->num_other_src_ranks;
        weight_provenance[n].servant_ranks =
          malloc ( source_target_relation->num_other_src_ranks * sizeof((*weight_provenance).servant_ranks) );
        for ( i = 0; i < source_target_relation->num_other_src_ranks; ++i ) 
          weight_provenance[n].servant_ranks[i] = source_target_relation->other_src_ranks[i];
      }
      else weight_provenance[n].nbr_servant_ranks = -1 * source_target_relation->num_other_src_ranks;
    }

    i = 0;

    // loop over subdomains and collect geographical information plus provenance data for each cell

    for ( src_subdomain_idx = 0; src_subdomain_idx < num_subdomains; ++src_subdomain_idx ) {

      grid = get_subdomain_grid ( *method_conserv->field->domain, src_subdomain_idx );

      int const * global_src_ids = get_global_ids ( method_conserv->field->domain, src_subdomain_idx, CELL );

      for ( j = 0; j < *source_target_relation->num_overlapping_src_cells_per_subdomain; ++j ) {

        // do not consider halo cells for the weights to avoid duplication

        if ( is_halo_value ( method_conserv->field->domain, src_subdomain_idx, CELL,
                             global_src_ids[source_target_relation->overlapping_src_cells[src_subdomain_idx][j]],
                             (unsigned *)&rank)) nSourceCells--;
        else {

          // add cell for weight calculation

          get_grid_cell ( *grid, source_target_relation->overlapping_src_cells[src_subdomain_idx][j], &SourceCell[i] );
          weight_provenance[n].source_cell_id[i] = 
            global_src_ids[source_target_relation->overlapping_src_cells[src_subdomain_idx][j]];
          weight_provenance[n].source_cell_rank[i] = comm_rank; 
          ++i;

        }
      }
    }

    // store current size of weight_provenance[n].weight

    weight_provenance[n].nbr_weights = nSourceCells;

    // Rene: make the reordering optional

    unsigned reorder_cells = 0;

    for ( i = 1; i < nSourceCells; ++i )
      if ( weight_provenance[n].source_cell_id[i] < weight_provenance[n].source_cell_id[i-1] ) reorder_cells = 1;

    if ( reorder_cells == 1 )
      reorder_source_cells ( nSourceCells, SourceCell, &weight_provenance[n] );

    // determine the partial weights. the sequence of returned weights corresponds to the sequence
    // of ingoing SourceCells (and the sequence of source cell ids).

    polygon_partial_weights ( nSourceCells, SourceCell, TargetCell, weight_provenance[n].weight );

  }

  // from hereon we work with the weight_provenance data which does not contain any halo cells

  for ( i = 0; i < nmaxSourceCells; ++i )
    free_grid_cell ( &SourceCell[i] );

  free(SourceCell);

  free_grid_cell ( &TargetCell );

  int *receives_rank_list;
  int receives_rank_list_size = 0;
  int *num_receives = 0;
  int *sends_rank_list;
  int sends_rank_list_size = 0;
  int *num_sends = 0;
  int in_place;

  // detetermine the send and receive operations

  for ( n = 0; n < num_cells; ++n ) {

    if ( weight_provenance[n].nbr_servant_ranks != 0 ) {

      // prepare exchange among source cells for this target.
      // note that master_rank can be different for individual target cells.

      if ( weight_provenance[n].master_rank == comm_rank ) {

        // build/fill receive lists

        for ( i = 0; i < weight_provenance[n].nbr_servant_ranks; ++i ) {

          ENSURE_ARRAY_SIZE ( receives_rank_list, receives_rank_list_size,
                              *num_receives+1 );

          in_place = insertion_sort_int ( weight_provenance[n].servant_ranks[i],
                                          receives_rank_list, num_receives );
        }
      }

      else {

        // build/fill send lists

        ENSURE_ARRAY_SIZE ( sends_rank_list, sends_rank_list_size, *num_sends+1 );

        in_place = insertion_sort_int ( weight_provenance[n].master_rank,
                                        sends_rank_list, num_sends );
      }

    }

  }

  for ( n = 0; n < num_cells; ++n ) {

    if ( weight_provenance[n].nbr_servant_ranks != 0 ) {

      // prepare exchange among source cells for this target.
      // note that master_rank can be different for individual target cells.

      if ( weight_provenance[n].master_rank == comm_rank ) {

        // find rank receive lists

        for ( i = 0; i < weight_provenance[n].nbr_servant_ranks; ++i ) {

          weight_provenance[n].rank_list_index = index_location ( receives_rank_list_size,
                                                                  receives_rank_list,
                                                                  weight_provenance[n].servant_ranks[i] );
        }
      }

      else {

        // find rank send lists

        weight_provenance[n].rank_list_index = index_location ( sends_rank_list_size,
                                                                sends_rank_list,
                                                                weight_provenance[n].master_rank );
      }
    }

    else {
      // no exchange among source cells for this target
      weight_provenance[n].rank_list_index = -1;
    }
  }

  free(sends_rank_list);
  free(receives_rank_list);

  // fill send buffer
  // todo: initialise send_msg[index].nbr_weights and send_msg[index].nbr_target_cells

  struct send_buffer {
    unsigned tgt_buffer_size;
    unsigned wgt_buffer_size;
    unsigned nbr_target_cells;
    unsigned nbr_target_weights;
    unsigned nbr_items[2];
    int * source_cell_id;
    int * target_cell_id;
    int * nbr_weights;
    double * weight;
  };

  struct send_buffer * send_msg;

  if ( *num_sends > 0 ) {

    send_msg = malloc ( *num_sends * sizeof(*send_msg) );

    for ( i = 0; i < *num_sends; ++i ) {
      send_msg[i].tgt_buffer_size = 0;
      send_msg[i].wgt_buffer_size = 0;
      send_msg[i].nbr_items[0]    = 0;
      send_msg[i].nbr_items[1]    = 0;
      send_msg[i].nbr_weights     = malloc ( send_msg[i].tgt_buffer_size * sizeof((*send_msg).nbr_weights) );
      send_msg[i].target_cell_id  = malloc ( send_msg[i].tgt_buffer_size * sizeof((*send_msg).target_cell_id) );
      send_msg[i].source_cell_id  = malloc ( send_msg[i].wgt_buffer_size * sizeof((*send_msg).source_cell_id) );
      send_msg[i].weight          = malloc ( send_msg[i].wgt_buffer_size * sizeof((*send_msg).weight) );
    }

    for ( n = 0; n < num_cells; ++n ) {

      if ( ( weight_provenance[n].master_rank == comm_rank ) &&
           ( weight_provenance[n].nbr_servant_ranks > 0    ) ) {

        int index = weight_provenance[n].rank_list_index;

        int j = send_msg[index].nbr_target_weights;

        send_msg[index].nbr_items[0]++;
        send_msg[index].nbr_items[1] += weight_provenance[n].nbr_weights;

        ENSURE_ARRAY_SIZE ( send_msg[index].nbr_weights,    send_msg[index].tgt_buffer_size, send_msg[index].nbr_items[0] );
        ENSURE_ARRAY_SIZE ( send_msg[index].target_cell_id, send_msg[index].tgt_buffer_size, send_msg[index].nbr_items[0] );

        ENSURE_ARRAY_SIZE ( send_msg[index].source_cell_id, send_msg[index].wgt_buffer_size, send_msg[index].nbr_items[1] );
        ENSURE_ARRAY_SIZE ( send_msg[index].weight,         send_msg[index].wgt_buffer_size, send_msg[index].nbr_items[1] );

        // store data in send buffer

        send_msg[index].target_cell_id[i] = weight_provenance[n].target_cell_id;
        send_msg[index].nbr_weights[i]    = weight_provenance[n].nbr_weights;

        for ( i = 0; i < weight_provenance[n].nbr_weights; ++i ) {
          send_msg[index].source_cell_id[j+i] = weight_provenance[n].source_cell_id[i];
          send_msg[index].weight[j+i]         = weight_provenance[n].weight[i];
        }

      }
    }
  }

  for ( i = 0; i < *num_sends; ++i ) {

    // send data before sending header, this does not give a
    // conflict as messages are identified by their tag.

    if ( send_msg[i].nbr_items[0] > 0 ) {

      comm_bsend ( &send_msg[i].target_cell_id, send_msg[i].nbr_items[0], COMM_INT, sends_rank_list[i],
                   method_conserv->tags.global_id_exchange, comm );

      comm_bsend ( &send_msg[i].nbr_weights, send_msg[i].nbr_items[0], COMM_INT, sends_rank_list[i],
                   method_conserv->tags.global_id_exchange, comm );
    }

    if ( send_msg[i].nbr_items[1] > 0 ) {

      comm_bsend ( &send_msg[i].source_cell_id, send_msg[i].nbr_items[1], COMM_INT, sends_rank_list[i],
                   method_conserv->tags.weights_exchange, comm );

      comm_bsend ( &send_msg[i].weight, send_msg[i].nbr_items[1], COMM_DBLE, sends_rank_list[i],
                   method_conserv->tags.weights_exchange, comm );
    }

    // send header

    comm_bsend ( &send_msg[i].nbr_items, 2, COMM_UINT, sends_rank_list[i],
                 method_conserv->tags.header1_exchange, comm );
  }

  free(send_msg);

  struct search_data_conserv * user_data;

  user_data = malloc(1 * sizeof(*user_data));

  // store data that is to be passed to do_search_final_conserv (via recv_callback_weights)
  user_data->method_stack = method;
  user_data->plan_stack = plan_stack;
  user_data->global_ids = global_ids;
  if ( user_data->x_coordinates != NULL )
       user_data->x_coordinates = x_coordinates;
  if ( user_data->y_coordinates != NULL )
       user_data->y_coordinates = y_coordinates;
  user_data->num_cells = num_cells;
  user_data->num_interpolated_cells = num_interpolated_cells;
  user_data->num_weights_messages_to_receive = *num_receives;
  user_data->num_accepts_messages_to_receive = *num_sends;
  user_data->weight_provenance = weight_provenance;

  // receive first header to get the length of data, all
  // following header messages are received inside recv_callback_weights
  // for a well defined source use receives_rank_list[0], note
  // that these are currently freed and not available.

  if ( *num_receives > 0 )
    comm_recv_callback ( 2, COMM_UINT, COMM_ANYSOURCE,
                         method_conserv->tags.header1_exchange,
                         comm, user_data, recv_callback_weights, NULL );

  // 2nd part
  //
  // upon returning from comm_recv_callback_weights the weight list shall be complete.
  // now we can check whether the source cell information is complete for the
  // target cells. The master ranks send back a list of target cells which can
  // be processed (are accepted) by the master. Thus, these can be erased on the
  // servant side (see recv_callback_accepts)

  static double const tol = 1.0e-13;

  int nmax_sends = 0;

  sends_rank_list_size = 0;
  *num_sends = 0;

  *num_interpolated_cells = num_cells;

  for ( n = 0; n < num_cells; ++n ) {

    double weight_sum = 1.0;

    // criterion for not being able to handle target cells
    // consider masks as well

    for ( m = 0; m < weight_provenance[n].nbr_weights; m++ )
      weight_sum -= weight_provenance[n].weight[m];

    if ( weight_sum > tol ) *num_interpolated_cells--;

    // Rene: somewhere masters own target cells need to be flagged as well.
 
    if ( ( weight_provenance[n].master_rank == comm_rank ) &&
         ( weight_provenance[n].nbr_servant_ranks > 0    ) ) {

      for ( m = 0; m < weight_provenance[n].nbr_servant_ranks; ++m ) {

        ENSURE_ARRAY_SIZE ( sends_rank_list, sends_rank_list_size, *num_sends+1 );

        int in_place = insertion_sort_int ( weight_provenance[n].servant_ranks[m],
                                            sends_rank_list, num_sends );
      }

      ENSURE_ARRAY_SIZE ( send_msg, nmax_sends, *num_sends );

      for ( i = 0; i < nmax_sends; ++i )
        send_msg[i].nbr_items[0] = 0;

      for ( m = 0; m < weight_provenance[n].nbr_servant_ranks; ++m ) {

        int index = index_location ( *num_sends,
                                     sends_rank_list,
                                     weight_provenance[n].servant_ranks[m] );

        ENSURE_ARRAY_SIZE ( send_msg[index].target_cell_id,
                            send_msg[index].tgt_buffer_size,
                            send_msg[index].nbr_items[0] );

        if ( weight_sum < tol ) {

          // store target cell IDs which can be erased on the servant side in send buffer

          send_msg[index].nbr_items[0]++;
          send_msg[index].target_cell_id[i] = weight_provenance[n].target_cell_id;

        }
      }
    }

  }

  for ( i = 0; i < *num_sends; ++i ) {

    // send data before sending header, this does not give a
    // conflict as messages are identified by their tag.

    comm_bsend ( &send_msg[i].target_cell_id, send_msg[i].nbr_items[0], COMM_INT, sends_rank_list[i],
                 method_conserv->tags.accepts_exchange, comm );

    // send header

    comm_bsend ( &send_msg[i].nbr_items[0], 1, COMM_UINT, sends_rank_list[i],
                 method_conserv->tags.header2_exchange, comm );
  }

  free(sends_rank_list);
  free(send_msg);

  // receive target IDs that cann not be treated

  if ( *num_receives > 0 )
    comm_recv_callback ( 1, COMM_UINT, COMM_ANYSOURCE,
                         method_conserv->tags.header2_exchange,
                         comm, user_data, recv_callback_accepts, NULL );

  // do_search_final_conserv is called by the callback function in case
  // messages have to be processed from other source ranks. If no messages
  // are expected we call do_search_final_conserv here.

  if ( *num_receives == 0 )
    do_search_final_conserv ( user_data );
}

// -----------------------------------------------------------------------------

static void 
enddef_interpolation_method_conserv ( struct interpolation_method ** method ) {

  struct interpolation_method_conserv * method_conserv;

  method_conserv = (struct interpolation_method_conserv*)(method[0]);

  exchange_results_finish(method[0], method_conserv->tags.global_id_exchange, method_conserv->field->domain->comm);

  if (method[1] != NULL)
    method[1]->vtable->enddef(method + 1);
}

// -----------------------------------------------------------------------------

static void 
get_source_exchange_data_interpolation_method_conserv ( struct interpolation_method ** method,
                                                        struct interpolation_method_data_request *** data_request ) {

  struct interpolation_method_conserv * method_conserv;

  method_conserv = (struct interpolation_method_conserv*)(method[0]);

  *data_request = method_conserv->data_request;
  method_conserv->data_request = NULL;
}

// -----------------------------------------------------------------------------

static
void delete_interpolation_method_conserv ( struct interpolation_method * method ) {
  free(method);
}

// -----------------------------------------------------------------------------

static struct global_search *
get_global_search(struct interpolation_method * method) {
 
  return ((struct interpolation_method_conserv*)(method))->search;
} 

// -----------------------------------------------------------------------------

static void
recv_callback_weights ( struct communicator * comm, struct comm_message message, void * user_data ) {

  unsigned source_cell_size = 0;
  unsigned target_cell_size = 0;
  unsigned nbr_weights_size = 0;
  unsigned weights_size = 0;

  int * source_cell_ids;
  int * target_cell_ids;
  int * nbr_weights;
  double * weights;

  unsigned * nbr_items = (unsigned *)(message.buffer);
  unsigned    src_rank = (unsigned)(message.src_rank);

  struct search_data_conserv * data;
  struct interpolation_method_conserv * method_conserv;

  int i, n;

  data = user_data;
  method_conserv = (struct interpolation_method_conserv*)(data->method_stack[0]);

  if ( nbr_items[0] > 0 ) {

    ENSURE_ARRAY_SIZE ( target_cell_ids, target_cell_size, nbr_items[0] );
    ENSURE_ARRAY_SIZE ( nbr_weights, nbr_weights_size, nbr_items[0] );

    // receive list of target cell IDs
    comm_recv ( target_cell_ids, &nbr_items[0], COMM_INT, src_rank,
                method_conserv->tags.global_id_exchange, comm );

    // receive number of weights per target cell
    comm_recv ( nbr_weights, &nbr_items[0], COMM_INT, src_rank,
                method_conserv->tags.global_id_exchange, comm );
  }

  if ( nbr_items[1] > 0 ) {

    ENSURE_ARRAY_SIZE ( source_cell_ids, source_cell_size, nbr_items[1] );
    ENSURE_ARRAY_SIZE ( weights, weights_size, nbr_items[1] );

    // receive source cell IDs
    comm_recv ( source_cell_ids, &nbr_items[1], COMM_INT, src_rank,
                method_conserv->tags.weights_exchange, comm );

    // receive weights
    comm_recv ( weights, &nbr_items[1], COMM_DBLE, src_rank,
                method_conserv->tags.weights_exchange, comm );
  }

  int offset = 0;
  int list_offset = 0;

  for ( n = 0; n < data->num_cells; ++n ) {

    // stupid n^2 search to find matching m, something better is needed, probably a sorted lists

    unsigned m = 0;
    while ( target_cell_ids[m] != data->weight_provenance[n].target_cell_id ) ++m;

    if ( m == nbr_items[0] ) continue;
 
    // increase size of data->weight_provenance[m].source_cell_id

    data->weight_provenance[m].source_cell_id = 
      realloc ( data->weight_provenance[m].source_cell_id,
                ( data->weight_provenance[m].nbr_weights + nbr_weights[n] ) *
                sizeof(*(data->weight_provenance[m].source_cell_id)) );

    data->weight_provenance[m].source_cell_rank = 
      realloc ( data->weight_provenance[m].source_cell_rank,
                ( data->weight_provenance[m].nbr_weights + nbr_weights[n] ) *
                sizeof(*(data->weight_provenance[m].source_cell_rank)) );

    data->weight_provenance[m].weight = 
      realloc ( data->weight_provenance[m].weight,
                ( data->weight_provenance[m].nbr_weights + nbr_weights[n] ) *
                sizeof(*(data->weight_provenance[m].weight)) );

    offset = data->weight_provenance[m].nbr_weights;
    data->weight_provenance[m].nbr_weights += nbr_weights[n];

    for ( i = 0; i < nbr_weights[n]; ++i ) {
      data->weight_provenance[m].source_cell_rank[offset+i] = src_rank;
      data->weight_provenance[m].source_cell_id[offset+i] = source_cell_ids[list_offset+i];
      data->weight_provenance[m].weight[offset+i] = weights[list_offset+i];
    }

    list_offset += nbr_weights[n];

  }

  // decrement here for thread safety

  data->num_weights_messages_to_receive--;

  // send the next header message

  if ( data->num_weights_messages_to_receive > 0 ) {

    comm_recv_callback ( 2, COMM_UINT, COMM_ANYSOURCE,
                         method_conserv->tags.header1_exchange,
                         comm, user_data, recv_callback_weights, NULL );

  } else if ( data->num_accepts_messages_to_receive == 0 ) {

    do_search_final_conserv ( data );

  }

  free(source_cell_ids);
  free(target_cell_ids);
  free(nbr_weights);
  free(weights);
}

// -----------------------------------------------------------------------------

static void
recv_callback_accepts ( struct communicator * comm, struct comm_message message, void * user_data ) {

  unsigned target_cell_size = 0;

  int * target_cell_ids;

  unsigned * nbr_items = (unsigned *)(message.buffer);
  unsigned    src_rank = (unsigned)(message.src_rank);

  struct search_data_conserv * data;
  struct interpolation_method_conserv * method_conserv;

  int i;

  data = user_data;
  method_conserv = (struct interpolation_method_conserv*)(data->method_stack[0]);

  ENSURE_ARRAY_SIZE ( target_cell_ids, target_cell_size, nbr_items[0] );

  // receive list of target cell IDs that can be processed by the master

  comm_recv ( target_cell_ids, &nbr_items[0], COMM_INT, src_rank,
              method_conserv->tags.accepts_exchange, comm );

  // ... and remove those from the servants lists 

  int * global_ids_to_remove;
  unsigned list_size = 0;

  ENSURE_ARRAY_SIZE ( global_ids_to_remove, list_size, nbr_items[0] );

  for ( i = 0; i < nbr_items[0]; ++i ) {
    int in_place = insertion_sort_int ( target_cell_ids[i],
                                        global_ids_to_remove, &list_size );
  }

  remove_cells ( nbr_items[0], global_ids_to_remove, data );

  // decrement here for thread safety

  data->num_accepts_messages_to_receive--;

  // send the next header message

  if ( data->num_accepts_messages_to_receive > 0 )

    comm_recv_callback ( 1, COMM_UINT, COMM_ANYSOURCE,
                         method_conserv->tags.header2_exchange,
                         comm, user_data, recv_callback_accepts, NULL );

  else if ( data->num_weights_messages_to_receive == 0 )

    do_search_final_conserv ( data );

  free(target_cell_ids);
  free(global_ids_to_remove);

}

// -----------------------------------------------------------------------------

static void
set_finish_callback ( struct interpolation_method * method,
                      void (*callback)(void * user_data),
                      void * user_data ) {

  struct interpolation_method_conserv * method_conserv;

  method_conserv = (struct interpolation_method_conserv*)method;
   
  method_conserv->finish_callback = callback;
  method_conserv->finish_user_data = user_data;
}
