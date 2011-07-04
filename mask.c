#include <stdlib.h>
#include <float.h>

#include "points.h"
#include "mask.h"

struct no_value_mask {

   unsigned * indices;
   unsigned num_indices;
   double undef_value;
};

int no_value_callback(void * no_value_data, double * dummy, double * tgt_points) {

   unsigned i;
   struct no_value_mask * mask;

   mask = no_value_data;

   for (i = 0; i < mask->num_indices; ++i) {

      tgt_points[mask->indices[i]] = mask->undef_value;
   }

   return 0;
}

void apply_mask(struct mask mask, enum mask_handling handling, struct points src_points,
                struct points tgt_points, struct interpolation * interpolation) {

   unsigned * masked_tgt_point_indices;
   unsigned num_masked_tgt_points;

   masked_tgt_point_indices = NULL;
   num_masked_tgt_points = 0;

   if (mask.type == SOURCE) {

      if ((mask.location != src_points.location) ||
          (mask.base_grid != src_points.base_grid)) {

            // TODO: needs proper error handling
            exit(EXIT_FAILURE);
      }

      switch (tgt_points.location) {

         case CELL:

         default:
            // TODO: needs proper error handling
            exit(EXIT_FAILURE);
      };

   } else if (mask.type == TARGET) {

      if ((mask.location != tgt_points.location) ||
          (mask.base_grid != tgt_points.base_grid)) {

            // TODO: needs proper error handling
            exit(EXIT_FAILURE);
      }

      unsigned i, j;

      // count the masked points
      for (i = 0, num_masked_tgt_points = 0; i < get_data_size(tgt_points); ++i)
         if (mask.mask[i] != 0) ++num_masked_tgt_points;

      masked_tgt_point_indices = malloc(num_masked_tgt_points * sizeof(masked_tgt_point_indices[0]));

      for (i = 0, j = 0; i < get_data_size(tgt_points); ++i)
         if (mask.mask[i] != 0) masked_tgt_point_indices[j++] = i;

      clear_target_points(interpolation, masked_tgt_point_indices, num_masked_tgt_points);

   } else {
      // TODO: needs proper error handling
      exit(EXIT_FAILURE);
   }

   switch (handling) {

      case (NOVALUE) :
      {
         free(masked_tgt_point_indices);
         masked_tgt_point_indices = NULL;
         num_masked_tgt_points = 0;
         break;
      }
      case (UNDEF) :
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
