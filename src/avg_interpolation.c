#include <stdlib.h>
#include "utils.h"
#include "avg_interpolation.h"

void init_avg_interpolation (struct interpolation * interpolation,
                             struct const_dep_list deps) {

   unsigned i, j;
   unsigned curr_num_src_corners;
   double curr_weight, * curr_weight_pointer;

   interpolation->size_tgt_to_src = 1;
   interpolation->tgt_to_src = malloc(1 * sizeof(interpolation->tgt_to_src[0]));

   init_dep_list(&(interpolation->tgt_to_src[0]));
   copy_dep_list(deps, &(interpolation->tgt_to_src[0]));

   interpolation->weights = malloc (1 * sizeof(interpolation->weights[0]));
   interpolation->weights[0] = malloc (get_total_num_dependencies(interpolation->tgt_to_src[0]) *
                                       sizeof(interpolation->weights[0][0]));

   curr_weight_pointer = interpolation->weights[0];

   // for all target points
   for (i = 0; i < interpolation->tgt_to_src[0].num_elements; ++i) {

      curr_num_src_corners = interpolation->tgt_to_src[0].num_deps_per_element[i];

      if (curr_num_src_corners > 0) {

         curr_weight = 1.0 / (double)(curr_num_src_corners);

         for (j = 0; j < curr_num_src_corners; ++j) {

            curr_weight_pointer[j] = curr_weight;
         }

         curr_weight_pointer += curr_num_src_corners;
      }
   }
}
