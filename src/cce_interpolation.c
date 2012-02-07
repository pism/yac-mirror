#include <stdlib.h>

#include "utils.h"
#include "grid.h"
#include "points.h"

#include "cce_interpolation.h"

struct points_collection {
   unsigned edge_idx, cell_idx, corner_idx;
   struct points * edge_points;
   struct points * cell_points;
   struct points * corner_points;
   unsigned num_target_points;
   struct dep_list * tgt_to_src_edge;
   struct dep_list * tgt_to_src_cell;
   struct dep_list * tgt_to_src_corner;
};

int do_cce_interpolation(void * user_data,
                         double ** src_points,
                         double * tgt_points) {

   unsigned i, j;

   struct points_collection * points_collection;

   points_collection = (struct points_collection *)user_data;

   unsigned curr_num_src_edge_points;
   unsigned curr_num_src_corner_points;
   unsigned curr_num_src_cell_points;

   unsigned const * curr_src_edge_points;
   unsigned const * curr_src_corner_points;
   unsigned const * curr_src_cell_point;

   double accu;
   
   for (i = 0; i < points_collection->num_target_points; ++i) {

      curr_num_src_edge_points = points_collection->tgt_to_src_edge->num_deps_per_element[i];
      curr_num_src_cell_points = points_collection->tgt_to_src_cell->num_deps_per_element[i];
      curr_num_src_corner_points = points_collection->tgt_to_src_corner->num_deps_per_element[i];

      curr_src_edge_points = get_dependencies_of_element(*(struct const_dep_list*)points_collection->tgt_to_src_edge, i);
      curr_src_corner_points = get_dependencies_of_element(*(struct const_dep_list*)points_collection->tgt_to_src_corner, i);
      curr_src_cell_point = get_dependencies_of_element(*(struct const_dep_list*)points_collection->tgt_to_src_cell, i);

      accu = 0;

      for (j = 0; j < curr_num_src_edge_points; ++j) {

         accu += src_points[points_collection->edge_idx][curr_src_edge_points[j]];
      }

      for (j = 0; j < curr_num_src_corner_points; ++j) {

         accu += src_points[points_collection->corner_idx][curr_src_corner_points[j]];
      }

      if (curr_num_src_cell_points == 1)
         accu += src_points[points_collection->cell_idx][curr_src_cell_point[0]];

      if (curr_num_src_edge_points + curr_num_src_cell_points +
          curr_num_src_corner_points != 0) {

         tgt_points[i] = accu / (double)(curr_num_src_edge_points +
                                         curr_num_src_cell_points +
                                         curr_num_src_corner_points);
      }
   }

   return EXIT_SUCCESS;
}

void init_cce_interpolation (struct interpolation * interpolation,
                             struct points * src_points,
                             struct points tgt_points,
                             struct const_dep_list deps) {

   unsigned i;

   struct grid * base_grid;

   base_grid = get_base_grid(src_points);

   struct points_collection * points_collection;

   points_collection = malloc (1 * sizeof (points_collection[0]));

   for (i = 0; i < 3; ++i) {

      if (base_grid != get_base_grid(src_points+i)) {

         abort_message ( "Base grids differ!",  __FILE__, __LINE__ );

      }

      if (src_points[i].location == EDGE) {
         points_collection->edge_idx = i;
         points_collection->edge_points = &src_points[i];
      } else if (src_points[i].location == CORNER) {
         points_collection->corner_idx = i;
         points_collection->corner_points = &src_points[i];
      } else if (src_points[i].location == CELL) {
         points_collection->cell_idx = i;
         points_collection->cell_points = &src_points[i];
      }
   }

   interpolation->weights = NULL;

   register_interpolation_adjustment(interpolation, do_cce_interpolation,
                                     points_collection);

   unsigned num_tgt_points;

   num_tgt_points = get_data_size(tgt_points);

   points_collection->num_target_points = num_tgt_points;

   unsigned * num_src_deps_per_tgt_edge,
            * num_src_deps_per_tgt_corner,
            * num_src_deps_per_tgt_cell;
   unsigned num_total_src_deps_per_tgt_corner,
            num_total_src_deps_per_tgt_cell,
            num_total_src_deps_per_tgt_edge;
   unsigned curr_src_cell;

   num_src_deps_per_tgt_edge = calloc(num_tgt_points, sizeof(num_src_deps_per_tgt_edge[0]));
   num_src_deps_per_tgt_corner = calloc(num_tgt_points, sizeof(num_src_deps_per_tgt_corner[0]));
   num_src_deps_per_tgt_cell = calloc(num_tgt_points, sizeof(num_src_deps_per_tgt_cell[0]));

   num_total_src_deps_per_tgt_corner = 0;
   num_total_src_deps_per_tgt_cell = 0;
   num_total_src_deps_per_tgt_edge = 0;

   for (i = 0; i < num_tgt_points; ++i) {

      // there should only be one source cell per target points, or there is an error
      if (deps.num_deps_per_element[i] > 1) {

         abort_message ( "ERROR: more than one source cell per target point", __FILE__, __LINE__ );

      } else if (deps.num_deps_per_element[i] == 0) {

         num_src_deps_per_tgt_cell[i] = 0;
         num_src_deps_per_tgt_corner[i] = 0;
         num_src_deps_per_tgt_edge[i] = 0;

      } else {
      
         curr_src_cell = get_dependencies_of_element(deps, i)[0];
         num_src_deps_per_tgt_cell[i] = 1;
         num_total_src_deps_per_tgt_cell++;
         num_src_deps_per_tgt_edge[i] = get_num_cell_edges(*base_grid, curr_src_cell);
         num_total_src_deps_per_tgt_edge += num_src_deps_per_tgt_edge[i];
         num_src_deps_per_tgt_corner[i] = get_num_cell_corners(*base_grid, curr_src_cell);
         num_total_src_deps_per_tgt_corner += num_src_deps_per_tgt_corner[i];
      }
   }

   unsigned * dependencies_edge,
            * dependencies_corner,
            * dependencies_cell;

   dependencies_cell = malloc (num_total_src_deps_per_tgt_cell * sizeof (dependencies_cell[0]));
   dependencies_edge = malloc (num_total_src_deps_per_tgt_edge * sizeof (dependencies_edge[0]));
   dependencies_corner = malloc (num_total_src_deps_per_tgt_corner * sizeof (dependencies_corner[0]));

   num_total_src_deps_per_tgt_corner = 0;
   num_total_src_deps_per_tgt_cell = 0;
   num_total_src_deps_per_tgt_edge = 0;

   unsigned j;

   unsigned num_curr_src_points;
   unsigned const * curr_src_points;

   for (i = 0; i < num_tgt_points; ++i) {

      if (deps.num_deps_per_element[i] == 0) continue;

      curr_src_cell = get_dependencies_of_element(deps, i)[0];

      dependencies_cell[num_total_src_deps_per_tgt_cell++] = curr_src_cell;

      num_curr_src_points = get_num_cell_corners(*base_grid, curr_src_cell);
      curr_src_points = get_cell_corner_indices(*base_grid, curr_src_cell);

      for (j = 0; j < num_curr_src_points; ++j) {

         dependencies_corner[num_total_src_deps_per_tgt_corner+j] = curr_src_points[j];
      }
      num_total_src_deps_per_tgt_corner += num_curr_src_points;

      num_curr_src_points = get_num_cell_edges(*base_grid, curr_src_cell);
      curr_src_points = get_cell_edge_indices(base_grid, curr_src_cell);

      for (j = 0; j < num_curr_src_points; ++j) {

         dependencies_edge[num_total_src_deps_per_tgt_edge+j] = curr_src_points[j];
      }
      num_total_src_deps_per_tgt_edge += num_curr_src_points;
   }

   interpolation->size_tgt_to_src = 3;
   interpolation->tgt_to_src = malloc(3 * sizeof(interpolation->tgt_to_src[0]));

   points_collection->tgt_to_src_edge = interpolation->tgt_to_src+points_collection->edge_idx;
   points_collection->tgt_to_src_cell = interpolation->tgt_to_src+points_collection->cell_idx;
   points_collection->tgt_to_src_corner = interpolation->tgt_to_src+points_collection->corner_idx;

   set_dependencies(interpolation->tgt_to_src+points_collection->edge_idx,
                    num_tgt_points, num_src_deps_per_tgt_edge, dependencies_edge);
   set_dependencies(interpolation->tgt_to_src+points_collection->corner_idx,
                    num_tgt_points, num_src_deps_per_tgt_corner, dependencies_corner);
   set_dependencies(interpolation->tgt_to_src+points_collection->cell_idx,
                    num_tgt_points,num_src_deps_per_tgt_cell, dependencies_cell);
}
