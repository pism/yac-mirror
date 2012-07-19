#include <stdlib.h>
#include <string.h>

#include "field_interpolation.h"
#include "field_interpolation_src.h"
#include "field_interpolation_src_tgt.h"
#include "field_interpolation_tgt.h"
#include "interpolation_method.h"
#include "interpolation_plan.h"
#include "utils.h"
#include "ensure_array_size.h"
#include "global_search.h"

/**
 * initialisation routines for target and source processes
 */
struct field_interpolation *
new_field_interpolation_mask(struct coupling_field * field,
                             struct global_search * search,
                             char * other_field_name,
                             unsigned is_source, unsigned is_target,
                             struct interpolation_method ** methods,
                             unsigned points_idx,
                             enum field_interpolation_tgt_mask_handling mask_handling) {


   if (is_source && is_target)
      return new_field_interpolation_src_tgt_mask(field, search, other_field_name,
                                                  methods, points_idx, mask_handling);
   else if (is_source)
      return new_field_interpolation_src(field, search, other_field_name, methods);
   else if (is_target)
      return new_field_interpolation_tgt_mask(field, search, other_field_name,
                                              points_idx, mask_handling);
   else
      return NULL;
}

/**
 * initialisation routines for target and source processes
 */
struct field_interpolation *
new_field_interpolation(struct coupling_field * field,
                        struct global_search * search,
                        char * other_field_name,
                        unsigned is_source, unsigned is_target,
                        struct interpolation_method ** methods,
                        unsigned points_idx) {


   if (is_source && is_target)
      return new_field_interpolation_src_tgt(field, search, other_field_name,
                                             methods, points_idx);
   else if (is_source)
      return new_field_interpolation_src(field, search, other_field_name, methods);
   else if (is_target)
      return new_field_interpolation_tgt(field, search, other_field_name, points_idx);
   else
      return NULL;
}

/**
 * enddef routine for source an target processes
 */
void enddef_field_interpolation(struct field_interpolation * interpolation) {

   interpolation->vtable->enddef(interpolation);
}

void put_field(struct field_interpolation * interpolation, double *** data) {

   interpolation->vtable->put(interpolation, data);
}

void get_field(struct field_interpolation * interpolation, double ** data) {

   interpolation->vtable->get(interpolation, data);
}

void delete_field_interpolation(struct field_interpolation * interpolation) {

   interpolation->vtable->delete(interpolation);
}
