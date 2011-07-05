#include <stdlib.h>
#include <string.h>
#include <float.h>

#include "interpolation.h"
#include "avg_interpolation.h"
#include "wavg_interpolation.h"
#include "utils.h"

void init_interpolation (struct interpolation * interpolation,
                         struct grid src_grid, struct grid tgt_grid,
                         struct const_dep_list deps,
                         enum interpolation_type type) {

   interpolation->callback = NULL;
   interpolation->callback_user_data = NULL;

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

   if (source.callback == NULL) {

      destination->callback = source.callback;
      destination->callback_user_data = source.callback_user_data;

   } else {
      unsigned num_callbacks;

      num_callbacks = 0;

      while (destination->callback[num_callbacks] != NULL) ++num_callbacks;

      destination->callback = malloc ((num_callbacks+1) * sizeof (destination->callback[0]));
      destination->callback_user_data = malloc ((num_callbacks+1) * sizeof (destination->callback_user_data[0]));

      unsigned i;

      for (i = 0; i <= num_callbacks; ++i) {

         destination->callback[i] = source.callback[i];
         destination->callback_user_data[i] = source.callback_user_data[i];
      }
   }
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
   };

   // if a callback function is registered
   if (interpolation.callback != NULL) {

      interpolation_callback * curr_callback;
      void ** curr_callback_user_data;

      curr_callback = interpolation.callback;
      curr_callback_user_data = interpolation.callback_user_data;

      while (*curr_callback != NULL) {

         int ret = (*curr_callback)(*curr_callback_user_data,
                                    src_data_points, tgt_data_points);

         ++curr_callback, ++curr_callback_user_data;

         if (ret) {

            // TODO: requires proper error handling
            exit(EXIT_FAILURE);
         }
      }
   }
}

void register_interpolation_adjustment(struct interpolation * interpolation, 
                                       interpolation_callback callback,
                                       void * user_data) {

   unsigned num_callbacks;

   num_callbacks = 0;
   if (interpolation->callback != NULL)
      while (interpolation->callback[num_callbacks] != NULL) ++num_callbacks;

   interpolation->callback = realloc (interpolation->callback,
      (num_callbacks+2) * sizeof (interpolation->callback[0]));
   interpolation->callback_user_data = realloc (interpolation->callback_user_data,
      (num_callbacks+2) * sizeof (interpolation->callback_user_data[0]));

   interpolation->callback[num_callbacks] = callback;
   interpolation->callback_user_data[num_callbacks] = user_data;
   interpolation->callback[num_callbacks+1] = NULL;
   interpolation->callback_user_data[num_callbacks+1] = NULL;
}

void clear_target_points(struct interpolation * interpolation,
                         unsigned * target_point_indices, unsigned num_target_points) {

   unsigned i, j, offset;
   unsigned curr_target_point;
   unsigned num_deps_to_remove;

   num_deps_to_remove = 0;

   // adjust the weights
   for (i = 0; i < num_target_points; ++i) {

      if (target_point_indices[i] == (unsigned)-1) continue;

      curr_target_point = target_point_indices[i];
      offset = get_dependency_offset(interpolation->tgt_to_src, curr_target_point);

      num_deps_to_remove += interpolation->tgt_to_src.num_deps_per_element[curr_target_point];

      for (j = 0; j < interpolation->tgt_to_src.num_deps_per_element[curr_target_point]; ++j) {

         interpolation->weights[offset + j] = DBL_MAX;
      }
   }

   double * new_weights;

   new_weights = malloc ((get_total_num_dependencies(interpolation->tgt_to_src) -
                         num_deps_to_remove) * sizeof (new_weights[0]));

   for (i = 0, j = 0; i < get_total_num_dependencies(interpolation->tgt_to_src); ++i) {

      if (interpolation->weights[i] != DBL_MAX)
         new_weights[j++] = interpolation->weights[i];
   }

   free(interpolation->weights);
   interpolation->weights = new_weights;

   // adjust the dependency list
   remove_dependencies_of_elements(&(interpolation->tgt_to_src),
                                   target_point_indices, num_target_points);
}

void clear_source_points(struct interpolation * interpolation,
                         unsigned * source_point_indices, unsigned num_source_points) {

   unsigned i, j, k;

   unsigned const * curr_src_points;
   unsigned num_curr_src_points;
   unsigned offset;
   unsigned num_deps_to_remove;

   num_deps_to_remove = 0;

   // adjust the weights
   for (i = 0; i < num_source_points; ++i) {

      if (source_point_indices[i] == (unsigned)-1) continue;

      for (j = 0; j < interpolation->tgt_to_src.num_elements; ++j) {

         curr_src_points = get_dependencies_of_element(*(struct const_dep_list*)&(interpolation->tgt_to_src), j);
         num_curr_src_points = interpolation->tgt_to_src.num_deps_per_element[j];
         offset = get_dependency_offset(interpolation->tgt_to_src, j);

         for (k = 0; k < num_curr_src_points; ++k) {

            if (curr_src_points[k] == source_point_indices[i]) {

               interpolation->weights[offset + k] = DBL_MAX;
               num_deps_to_remove++;
            }
         }
      }
   }

   double * new_weights;

   new_weights = malloc ((get_total_num_dependencies(interpolation->tgt_to_src) -
                         num_deps_to_remove) * sizeof (new_weights[0]));

   for (i = 0, j = 0; i < get_total_num_dependencies(interpolation->tgt_to_src); ++i) {

      if (interpolation->weights[i] != DBL_MAX)
         new_weights[j++] = interpolation->weights[i];
   }

   free(interpolation->weights);
   interpolation->weights = new_weights;

   // adjust the dependency list
   remove_dependencies_of_indices(&(interpolation->tgt_to_src), source_point_indices,
                                  num_source_points);
}

void free_interpolation(struct interpolation * interpolation) {

   free_dep_list(&(interpolation->tgt_to_src));
   init_dep_list(&(interpolation->tgt_to_src));
   free(interpolation->weights);
   interpolation->weights = NULL;
   free(interpolation->callback);
   interpolation->callback = NULL;
   free(interpolation->callback_user_data);
   interpolation->callback_user_data = NULL;
}
