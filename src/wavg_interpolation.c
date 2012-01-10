#include <stdlib.h>
#include <math.h>

#include "dep_list.h"
#include "grid.h"
#include "wavg_interpolation.h"

// computes the great circle distance (radian) of two points
double gc_distance(double lon_a, double lat_a, double lon_b, double lat_b);

void init_wavg_interpolation (struct interpolation * interpolation,
                              struct grid src_grid, struct grid tgt_grid,
                              struct const_dep_list deps) {

   unsigned i, j;

   interpolation->size_tgt_to_src = 1;
   interpolation->tgt_to_src = malloc(1 * sizeof(interpolation->tgt_to_src[0]));

   init_dep_list(&(interpolation->tgt_to_src[0]));
   copy_dep_list(deps, &(interpolation->tgt_to_src[0]));

   interpolation->weights = malloc (1 * sizeof(interpolation->weights[0]));
   interpolation->weights[0] = malloc(get_total_num_dependencies(interpolation->tgt_to_src[0]) *
                                   sizeof(interpolation->weights[0][0]));

   unsigned max_num_src_per_tgt;

   max_num_src_per_tgt = 0;

   for (i = 0; i < interpolation->tgt_to_src[0].num_elements; ++i) {

      if (max_num_src_per_tgt < interpolation->tgt_to_src[0].num_deps_per_element[i])
         max_num_src_per_tgt = interpolation->tgt_to_src[0].num_deps_per_element[i];
   }

   unsigned const * curr_src_corners;
   double * curr_weight;

   double * distances, distance_sum;
   double tgt_x, tgt_y, src_x, src_y;

   distances = malloc (max_num_src_per_tgt * sizeof (distances[0]));

   curr_weight = interpolation->weights[0];

   for (i = 0; i < interpolation->tgt_to_src[0].num_elements; ++i) {

      if (interpolation->tgt_to_src[0].num_deps_per_element[i] == 0)
         continue;

      distance_sum = 0;

      tgt_x = tgt_grid.cell_corners_x[get_corner_x_coord(tgt_grid, i)];
      tgt_y = tgt_grid.cell_corners_y[get_corner_y_coord(tgt_grid, i)];

      curr_src_corners = get_dependencies_of_element(*(struct const_dep_list *)&(interpolation->tgt_to_src[0]), i);

      for (j = 0; j < interpolation->tgt_to_src[0].num_deps_per_element[i]; ++j) {

         src_x = src_grid.cell_corners_x[get_corner_x_coord(src_grid, curr_src_corners[j])];
         src_y = src_grid.cell_corners_y[get_corner_y_coord(src_grid, curr_src_corners[j])];

         distances[j] = gc_distance(tgt_x, tgt_y, src_x, src_y);
         distance_sum += distances[j];
      }

      for (j = 0; j < interpolation->tgt_to_src[0].num_deps_per_element[i]; ++j) {

         *curr_weight = distances[j] / distance_sum;
         ++curr_weight;
      }
   }
}

double gc_distance(double lon_a, double lat_a, double lon_b, double lat_b) {

   static double const rad = 3.14159265358979323846 / 180.0;

   double lat_a_, lat_b_;

   lat_a_ = lat_a * rad;
   lat_b_ = lat_b * rad;

   return acos (sin(lat_a_)*sin(lat_b_) + cos(lat_a_)*cos(lat_b_)*cos((lon_b - lon_a) * rad));
}
