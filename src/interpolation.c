#include <stdlib.h>
#include <string.h>
#include <float.h>

#include "utils.h"
#include "dep_list.h"
#include "points.h"
#include "interpolation.h"

#include "avg_interpolation.h"
#include "wavg_interpolation.h"
#include "cce_interpolation.h"

void init_interpolation(struct interpolation * interpolation,
                        enum interpolation_type type) {

   interpolation->callback = NULL;
   interpolation->callback_user_data = NULL;
   interpolation->type = type;
   interpolation->weights = NULL;
   interpolation->size_tgt_to_src = 0;
   interpolation->tgt_to_src = NULL;
}

void init_interpolation_g (struct interpolation * interpolation,
                           struct grid src_grid, struct grid tgt_grid,
                           struct const_dep_list deps,
                           enum interpolation_type type) {

   init_interpolation(interpolation, type);

   switch (type) {

      case (AVG) :
         init_avg_interpolation(interpolation, deps);
         break;
      case (WAVG) :
         init_wavg_interpolation(interpolation, src_grid, tgt_grid, deps);
         break;
      default:
         abort_message ( "ERROR: interpolation needs to be one of AVG|WAVG", __FILE__, __LINE__ );
   };
}

void init_interpolation_ps (struct interpolation * interpolation,
                            struct points * src_points,
                            unsigned size_tgt_to_src,
                            struct points tgt_points,
                            struct const_dep_list deps,
                            enum interpolation_type type) {

   init_interpolation(interpolation, type);

   interpolation->size_tgt_to_src = size_tgt_to_src;

   switch (type) {

      case AVG:
      case WAVG:
      {
         if (interpolation->size_tgt_to_src != 1)
            abort_message ( "ERROR: Wrong argument size_tgt_to_src", __FILE__, __LINE__ );

         init_interpolation_g(interpolation,
                              *get_point_grid(src_points),
                              *get_point_grid(&tgt_points),
                              deps, type);
         break;
      }
      case CORNER_CELL_EDGE_AVG:
      {
         if (interpolation->size_tgt_to_src != 3)
            abort_message ( "ERROR: size_tgt_to_src for CORNER_CELL_EDGE_AVG interpolation.", __FILE__, __LINE__ );

         unsigned num_matching_point_type[3] = {0,0,0};
         for (unsigned i = 0; i < 3; ++i) {
            if (src_points[i].location == CELL)
               num_matching_point_type[0]++;
            else if (src_points[i].location == CORNER)
               num_matching_point_type[1]++;
            else if (src_points[i].location == EDGE)
               num_matching_point_type[2]++;
         }

         if ((!num_matching_point_type[0]) || (!num_matching_point_type[1]) ||
             (!num_matching_point_type[2])) {

            abort_message ( "ERROR: CELL, CORNER or EDGE location is required..", __FILE__, __LINE__ );
	 }

         init_cce_interpolation(interpolation, src_points, tgt_points, deps);

         break;
      }
      default:

         abort_message ( "ERROR: Interpolation is not yet supported.", __FILE__, __LINE__ );

   };
}

void copy_interpolation (struct interpolation source, struct interpolation * destination) {


   unsigned i;


   *destination = source;

   if (source.size_tgt_to_src != 0) {

      destination->tgt_to_src = malloc (source.size_tgt_to_src *
                                        sizeof (destination->tgt_to_src[0]));
   
      for (i = 0; i < source.size_tgt_to_src; ++i) {

         copy_dep_list(*(struct const_dep_list*)(source.tgt_to_src+i), destination->tgt_to_src+i);
      }

      if (source.weights != NULL) {

         unsigned num_weights;

         
         destination->weights = malloc (source.size_tgt_to_src *
                                        sizeof (destination->weights[0]));

         for (i = 0; i < source.size_tgt_to_src; ++i) {

            num_weights = get_total_num_dependencies(destination->tgt_to_src[i]);
            destination->weights[i] = malloc(num_weights * sizeof(destination->weights[0][0]));

            memcpy(destination->weights[i], source.weights[i],
                   num_weights * sizeof(destination->weights[0][0]));
         }
      }
   }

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
                       double ** src_data_points,
                       double * tgt_data_points) {

   switch (interpolation.type) {

      case AVG:
      case WAVG:
      case CORNER_CELL_EDGE_AVG:
      {
         if (interpolation.weights == NULL)
            break;

         unsigned i, j, k;

         unsigned const * curr_src_corners;
         unsigned curr_num_src_corners;

         double accu;
         unsigned accu_was_set;
         double ** curr_weights;

         curr_weights = malloc(interpolation.size_tgt_to_src *
                               sizeof (curr_weights[0]));

         for (i = 0; i < interpolation.size_tgt_to_src; ++i)
            curr_weights[i] = interpolation.weights[i];

         // for all target points
         for (i = 0; i < interpolation.tgt_to_src[0].num_elements; ++i) {

            accu = 0;
            accu_was_set = 1 == 0;

            // for all source point assemblies
            for (j = 0; j < interpolation.size_tgt_to_src; ++j) {
               
               curr_num_src_corners = interpolation.tgt_to_src[j].num_deps_per_element[i];

               if (curr_num_src_corners > 0) {

                  accu_was_set = 1 == 1;

                  curr_src_corners = get_dependencies_of_element(
                     *(struct const_dep_list *)&(interpolation.tgt_to_src[j]), i);

                  for (k = 0; k < curr_num_src_corners; ++k) {

                     accu += src_data_points[j][curr_src_corners[k]] * curr_weights[j][0];
                     ++curr_weights[j];
                  }
               }
            }

            if (accu_was_set)
               tgt_data_points[i] = accu;
         }
         
         free(curr_weights);
         break;
      }
      default:

         abort_message ( "ERROR: Interpolation is not yet supported.", __FILE__, __LINE__ );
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

         if (ret)
            abort_message ( "ERROR: Internal problem with the callback mechanism.", __FILE__, __LINE__ );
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

   unsigned i, j, k, offset;
   unsigned curr_target_point;
   unsigned * num_deps_to_remove;

   num_deps_to_remove = calloc (interpolation->size_tgt_to_src,
                                sizeof (num_deps_to_remove[0]));

   // adjust the weights
   for (i = 0; i < num_target_points; ++i) {

      if (target_point_indices[i] == (unsigned)-1) continue;

      curr_target_point = target_point_indices[i];

      for (j = 0; j < interpolation->size_tgt_to_src; ++j) {

         offset = get_dependency_offset(interpolation->tgt_to_src[j], curr_target_point);

         num_deps_to_remove[j] += interpolation->tgt_to_src[j].num_deps_per_element[curr_target_point];

         for (k = 0; k < interpolation->tgt_to_src[j].num_deps_per_element[curr_target_point]; ++k) {

            interpolation->weights[j][offset + k] = DBL_MAX;
         }
      }
   }

   double * new_weights;

   for (i = 0; i < interpolation->size_tgt_to_src; ++i) {

      new_weights = malloc ((get_total_num_dependencies(interpolation->tgt_to_src[i]) -
                            num_deps_to_remove[i]) * sizeof (new_weights[0]));

      for (j = 0, k = 0; j < get_total_num_dependencies(interpolation->tgt_to_src[i]); ++j) {

         if (interpolation->weights[i][j] != DBL_MAX)
            new_weights[k++] = interpolation->weights[i][j];
      }

      free(interpolation->weights[i]);
      interpolation->weights[i] = new_weights;

      // adjust the dependency list
      remove_dependencies_of_elements(&(interpolation->tgt_to_src[i]),
                                      target_point_indices, num_target_points);
   }
   
   free(num_deps_to_remove);
}

void clear_source_points(struct interpolation * interpolation,
                         unsigned * source_point_indices, unsigned num_source_points,
                         unsigned source_point_assembly_index) {

   unsigned i, j, k;

   unsigned const * curr_src_points;
   unsigned num_curr_src_points;
   unsigned offset;
   unsigned num_deps_to_remove;

   num_deps_to_remove = 0;

   // adjust the weights
   for (i = 0; i < num_source_points; ++i) {

      if (source_point_indices[i] == (unsigned)-1) continue;

      for (j = 0; j < interpolation->tgt_to_src[source_point_assembly_index].num_elements; ++j) {

         curr_src_points = get_dependencies_of_element(*(struct const_dep_list*)&(interpolation->tgt_to_src[source_point_assembly_index]), j);
         num_curr_src_points = interpolation->tgt_to_src[source_point_assembly_index].num_deps_per_element[j];
         offset = get_dependency_offset(interpolation->tgt_to_src[source_point_assembly_index], j);

         for (k = 0; k < num_curr_src_points; ++k) {

            if (curr_src_points[k] == source_point_indices[i]) {

               interpolation->weights[source_point_assembly_index][offset + k] = DBL_MAX;
               num_deps_to_remove++;
            }
         }
      }
   }

   double * new_weights;

   new_weights = malloc ((get_total_num_dependencies(interpolation->tgt_to_src[source_point_assembly_index]) -
                         num_deps_to_remove) * sizeof (new_weights[0]));

   for (i = 0, j = 0; i < get_total_num_dependencies(interpolation->tgt_to_src[source_point_assembly_index]); ++i) {

      if (interpolation->weights[source_point_assembly_index][i] != DBL_MAX)
         new_weights[j++] = interpolation->weights[source_point_assembly_index][i];
   }

   free(interpolation->weights[source_point_assembly_index]);
   interpolation->weights[source_point_assembly_index] = new_weights;

   // adjust the dependency list
   remove_dependencies(&(interpolation->tgt_to_src[source_point_assembly_index]),
                       source_point_indices, num_source_points);
}

void free_interpolation(struct interpolation * interpolation) {

   unsigned i;

   for (i = 0; i < interpolation->size_tgt_to_src; ++i) {

      free_dep_list(&(interpolation->tgt_to_src[i]));
      init_dep_list(&(interpolation->tgt_to_src[i]));
   }
   if (interpolation->weights != NULL) {

      for (i = 0; i < interpolation->size_tgt_to_src; ++i) {
         free(interpolation->weights[i]);
         interpolation->weights[i] = NULL;
      }
   }
   free(interpolation->weights);
   interpolation->weights = NULL;
   free(interpolation->callback);
   interpolation->callback = NULL;
   free(interpolation->callback_user_data);
   interpolation->callback_user_data = NULL;
}
