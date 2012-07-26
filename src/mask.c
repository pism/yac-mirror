#include <stdlib.h>
#include <string.h>

#include "points.h"
#include "mask.h"

void init_mask(struct mask * mask, unsigned const * mask_values,
               struct points * points) {

   unsigned num_points;

   num_points = get_data_size(*points);

   mask->mask = malloc(num_points * sizeof(*(mask->mask)));

   memcpy(mask->mask, mask_values, num_points * sizeof(*(mask->mask)));
}

void free_mask(struct mask * mask) {

   free(mask->mask);
   mask->mask = NULL;
}
