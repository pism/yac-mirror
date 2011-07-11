#include <stdlib.h>
#include <float.h>

#include "points.h"
#include "mask.h"

struct no_value_mask {

   unsigned * indices;
   unsigned num_indices;
   double undef_value;
};

int no_value_callback(void * no_value_data, double ** dummy, double * tgt_points) {

   unsigned i;
   struct no_value_mask * mask;

   mask = no_value_data;

   for (i = 0; i < mask->num_indices; ++i) {

      if (mask->indices[i] != (unsigned)-1)
         tgt_points[mask->indices[i]] = mask->undef_value;
   }

   return 0;
}

void apply_mask(struct mask mask, enum mask_handling handling, struct points src_points,
                unsigned source_point_assembly_index, struct points tgt_points,
                struct interpolation * interpolation) {

   unsigned i, j;

   unsigned * masked_tgt_point_indices;
   unsigned num_masked_tgt_points;
   unsigned * partially_masked_tgt_point_indices;
   unsigned num_partially_masked_tgt_points;

   masked_tgt_point_indices = NULL;
   num_masked_tgt_points = 0;
   partially_masked_tgt_point_indices = NULL;
   num_partially_masked_tgt_points = 0;

   if (mask.type == SOURCE) {

      if ((mask.location != src_points.location) ||
          (mask.base_grid != src_points.base_grid)) {

            // TODO: needs proper error handling
            exit(EXIT_FAILURE);
      }

      unsigned * masked_src_points;
      unsigned num_masked_src_points;
      num_masked_src_points = 0;

      for (i = 0; i < get_data_size(src_points); ++i)
         if (mask.mask[i] != 0) ++num_masked_src_points;

      masked_src_points = malloc (num_masked_src_points * sizeof (masked_src_points[0]));

      num_masked_src_points = 0;
      for (i = 0; i < get_data_size(src_points); ++i)
         if (mask.mask[i] != 0) masked_src_points[num_masked_src_points++] = i;

      unsigned const * curr_src_points;
      unsigned num_curr_src_points;
      unsigned num_curr_masked_src_points;

      unsigned size_masked_tgt_point_indices;
      unsigned size_partially_masked_tgt_point_indices;
      unsigned inc_masked_tgt_point_indices;

      size_masked_tgt_point_indices = (double)get_data_size(tgt_points) *
                                      (double)num_masked_src_points /
                                      (double)get_data_size(src_points);
      inc_masked_tgt_point_indices = size_masked_tgt_point_indices / 10 + 1;
      size_partially_masked_tgt_point_indices = size_masked_tgt_point_indices;

      masked_tgt_point_indices = malloc(size_masked_tgt_point_indices *
                                 sizeof(masked_tgt_point_indices[0]));
      partially_masked_tgt_point_indices = malloc(size_partially_masked_tgt_point_indices *
                                 sizeof(partially_masked_tgt_point_indices[0]));

      for (i = 0; i < get_data_size(tgt_points); ++i) {

         num_curr_src_points = interpolation->tgt_to_src[source_point_assembly_index].num_deps_per_element[i];
         curr_src_points = get_dependencies_of_element(*(struct const_dep_list*)&(interpolation->tgt_to_src[source_point_assembly_index]), i);
         num_curr_masked_src_points = 0;

         for (j = 0; j < num_curr_src_points; ++j) {

            if (mask.mask[curr_src_points[j]] != 0) {

               num_curr_masked_src_points++;

               if (num_curr_masked_src_points == 1) {

                  if (num_masked_tgt_points + 1 > size_masked_tgt_point_indices) {

                     size_masked_tgt_point_indices += inc_masked_tgt_point_indices;
                     masked_tgt_point_indices = realloc(masked_tgt_point_indices,
                                                        size_masked_tgt_point_indices *
                                                        sizeof (masked_tgt_point_indices[0]));
                  }

                  masked_tgt_point_indices[num_masked_tgt_points++] = i;
               }
            }
         }

         if (num_curr_masked_src_points != 0 &&
             num_curr_masked_src_points != num_curr_src_points) {

            if (num_partially_masked_tgt_points + 1 > size_partially_masked_tgt_point_indices) {

               size_partially_masked_tgt_point_indices += inc_masked_tgt_point_indices;
               partially_masked_tgt_point_indices = realloc(partially_masked_tgt_point_indices,
                                                            size_partially_masked_tgt_point_indices *
                                                            sizeof (partially_masked_tgt_point_indices[0]));
            }

            partially_masked_tgt_point_indices[num_partially_masked_tgt_points++] = i;
         }
      } // (i = 0; i < get_data_size(tgt_points); ++i)

      masked_tgt_point_indices = realloc(masked_tgt_point_indices,
                                         num_masked_tgt_points *
                                         sizeof (masked_tgt_point_indices[0]));

      if ((handling == PARTIAL_NO) || (handling == PARTIAL_UN)) {

         clear_source_points(interpolation, masked_src_points, num_masked_src_points,
                             source_point_assembly_index);

         free(masked_src_points);
         masked_src_points = NULL;
         num_masked_src_points = 0;

         for (i = 0; i < num_masked_tgt_points; ++i) {

            for (j = 0; j < num_partially_masked_tgt_points; ++j) {

               if (masked_tgt_point_indices[i] == partially_masked_tgt_point_indices[j]) {

                  masked_tgt_point_indices[i] = (unsigned)-1;
                  break;
               }
            }
         }
      }

      free(partially_masked_tgt_point_indices);
      partially_masked_tgt_point_indices = NULL;
      num_partially_masked_tgt_points = 0;

   } else if (mask.type == TARGET) {

      if ((mask.location != tgt_points.location) ||
          (mask.base_grid != tgt_points.base_grid)) {

            // TODO: needs proper error handling
            exit(EXIT_FAILURE);
      }

      // count the masked points
      for (i = 0, num_masked_tgt_points = 0; i < get_data_size(tgt_points); ++i)
         if (mask.mask[i] != 0) ++num_masked_tgt_points;

      masked_tgt_point_indices = malloc(num_masked_tgt_points * sizeof(masked_tgt_point_indices[0]));

      for (i = 0, j = 0; i < get_data_size(tgt_points); ++i)
         if (mask.mask[i] != 0) masked_tgt_point_indices[j++] = i;

   } else {
      // TODO: needs proper error handling
      exit(EXIT_FAILURE);
   }

   if (num_masked_tgt_points != 0)
      clear_target_points(interpolation, masked_tgt_point_indices, num_masked_tgt_points);

   // handle target points that are masked or target points for which all associated
   // source points are masked
   switch (handling) {

      case NOVALUE:
      case PARTIAL_NO:
      {
         free(masked_tgt_point_indices);
         masked_tgt_point_indices = NULL;
         num_masked_tgt_points = 0;
         break;
      }
      case UNDEF:
      case PARTIAL_UN:
      {
         if (num_masked_tgt_points > 0) {
            struct no_value_mask * no_value_data;

            no_value_data = malloc (1 * sizeof (no_value_data[0]));

            no_value_data->indices = masked_tgt_point_indices;
            no_value_data->num_indices = num_masked_tgt_points;
            no_value_data->undef_value = mask.undef_value;

            register_interpolation_adjustment(interpolation, no_value_callback,
                                              no_value_data);
         }
         break;
      }
      case NEARNEIGH:
      case TNEARNEIGH:
      default:
         // TODO: needs proper error handling
         exit(EXIT_FAILURE);
   };
}

void init_mask (struct mask * mask, enum mask_type type, struct grid * grid,
                        enum location location, unsigned * points) {

   mask->location = location;
   mask->type = type;
   mask->mask = points;
   mask->base_grid = grid;
   mask->undef_value = DBL_MAX;
}

void set_undef_value(struct mask * mask, double undef) {
   mask->undef_value = undef;
}
