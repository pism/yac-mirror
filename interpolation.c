#include <stdlib.h>
#include <string.h>
#include "interpolation.h"
#include "avg_interpolation.h"
#include "wavg_interpolation.h"
#include "utils.h"

void init_interpolation (struct interpolation * interpolation,
                         struct grid src_grid, struct grid tgt_grid,
                         struct const_dep_list deps,
                         enum interpolation_type type) {

   switch (type) {

      case (AVERAGE) :
         interpolation->type = type;
         init_avg_interpolation(interpolation, deps);
         break;
      case (WAVERAGE) :
         interpolation->type = type;
         init_wavg_interpolation(interpolation, src_grid, tgt_grid, deps);
         break;
      default:
         //TODO: requires error handling
         break;
   };
}

void copy_interpolation (struct interpolation source, struct interpolation * destination) {

   destination->type = source.type;

   init_dep_list(&(destination->tgt_to_src));
   copy_dep_list(*(struct const_dep_list*)&(source.tgt_to_src), &(destination->tgt_to_src));

   unsigned num_weights;

   num_weights = get_total_num_dependencies(destination->tgt_to_src);
   destination->weights = malloc(num_weights * sizeof(destination->weights[0]));

   memcpy(destination->weights, source.weights, num_weights * sizeof(destination->weights[0]));
}

void do_interpolation (struct interpolation interpolation,
                       double * src_data_points,
                       double * tgt_data_points) {

   switch (interpolation.type) {

      case (AVERAGE):
      case (WAVERAGE):
      {
         unsigned i, j;

         unsigned const * curr_src_corners;
         unsigned curr_num_src_corners;

         double accu;
         double * curr_weight;

         curr_weight = interpolation.weights;

         // for all target points
         for (i = 0; i < interpolation.tgt_to_src.num_elements; ++i) {

            curr_num_src_corners = interpolation.tgt_to_src.num_deps_per_element[i];

            if (curr_num_src_corners > 0) {

               curr_src_corners = get_dependencies_of_element(
                  *(struct const_dep_list *)&(interpolation.tgt_to_src), i);

               accu = 0;

               for (j = 0; j < curr_num_src_corners; ++j) {

                  accu += src_data_points[curr_src_corners[j]] * curr_weight[0];
                  ++curr_weight;
               }

               tgt_data_points[i] = accu;
            }
         }
         break;
      }
      default:
         //TODO: requires error handling
         break;
   }
}