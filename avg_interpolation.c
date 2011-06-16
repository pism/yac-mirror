#include "utils.h"
#include "avg_interpolation.h"

void init_avg_interpolation (struct avg_interpolation * interpolation,
                             struct const_dep_list deps) {

   init_dep_list(&(interpolation->tgt_to_src));
   copy_dep_list(deps, &(interpolation->tgt_to_src));
}

void do_avg_interpolation (struct avg_interpolation interpolation,
                           double * src_data_points,
                           double * tgt_data_points) {

   unsigned i, j;

   unsigned const * curr_src_corners;
   unsigned curr_num_src_corners;

   double accu;

   // for all target points
   for (i = 0; i < interpolation.tgt_to_src.num_elements; ++i) {

      curr_num_src_corners = interpolation.tgt_to_src.num_deps_per_element[i];

      if (curr_num_src_corners > 0) {

         curr_src_corners = get_dependencies_of_element(
            *(struct const_dep_list *)&(interpolation.tgt_to_src), i);

         accu = 0;

         for (j = 0; j < curr_num_src_corners; ++j) {

            accu += src_data_points[curr_src_corners[j]];
         }

         tgt_data_points[i] = accu / (double)curr_num_src_corners;
      }
   }
}