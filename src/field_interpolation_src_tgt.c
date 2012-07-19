#include <stdlib.h>

#include "field_interpolation.h"
#include "field_interpolation_src_tgt.h"
#include "field_interpolation_src.h"
#include "field_interpolation_tgt.h"

static void
field_interpolation_src_tgt_enddef(struct field_interpolation * interpolation);
static void
field_interpolation_src_tgt_put(struct field_interpolation * interpolation,
                                double *** data);
static void
field_interpolation_src_tgt_get(struct field_interpolation * interpolation,
                                double ** data);
static void
field_interpolation_src_tgt_delete(struct field_interpolation * interpolation);

static struct field_interpolation_vtable field_interpolation_src_tgt_vtable = {
                                       field_interpolation_src_tgt_enddef,
                                       field_interpolation_src_tgt_put,
                                       field_interpolation_src_tgt_get,
                                       field_interpolation_src_tgt_delete};

struct field_interpolation_src_tgt {

   // basic field interpolation data
   struct field_interpolation_vtable * vtable;

   // source+target field interpolation data
   struct field_interpolation * inter_src, * inter_tgt;
};

struct field_interpolation *
new_field_interpolation_src_tgt_mask(struct coupling_field * field,
                                     struct global_search * search,
                                     char * other_field_name,
                                     struct interpolation_method ** methods,
                                     unsigned points_idx,
                                     enum field_interpolation_tgt_mask_handling mask_handling) {

   struct field_interpolation_src_tgt * inter_src_tgt;

   inter_src_tgt = malloc(1 * sizeof(*inter_src_tgt));

   inter_src_tgt->vtable = &field_interpolation_src_tgt_vtable;
   inter_src_tgt->inter_src = new_field_interpolation_src(field, search,
                                                          other_field_name, methods);
   inter_src_tgt->inter_tgt = new_field_interpolation_tgt_mask(field, search,
                                                               other_field_name,
                                                               points_idx,
                                                               mask_handling);

   return (struct field_interpolation*)inter_src_tgt;
}

struct field_interpolation *
new_field_interpolation_src_tgt(struct coupling_field * field,
                                struct global_search * search,
                                char * other_field_name,
                                struct interpolation_method ** methods,
                                unsigned points_idx) {

   struct field_interpolation_src_tgt * inter_src_tgt;

   inter_src_tgt = malloc(1 * sizeof(*inter_src_tgt));

   inter_src_tgt->vtable = &field_interpolation_src_tgt_vtable;
   inter_src_tgt->inter_src = new_field_interpolation_src(field, search,
                                                          other_field_name, methods);
   inter_src_tgt->inter_tgt = new_field_interpolation_tgt(field, search,
                                                          other_field_name, points_idx);

   return (struct field_interpolation*)inter_src_tgt;
}

static void
field_interpolation_src_tgt_enddef(struct field_interpolation * interpolation) {

   struct field_interpolation_src_tgt * inter_src_tgt;

   inter_src_tgt = (struct field_interpolation_src_tgt *)interpolation;

   inter_src_tgt->inter_src->vtable->enddef(inter_src_tgt->inter_src);
   inter_src_tgt->inter_tgt->vtable->enddef(inter_src_tgt->inter_tgt);
}

static void
field_interpolation_src_tgt_put(struct field_interpolation * interpolation,
                                double *** data) {

   struct field_interpolation_src_tgt * inter_src_tgt;

   inter_src_tgt = (struct field_interpolation_src_tgt *)interpolation;

   inter_src_tgt->inter_src->vtable->put(inter_src_tgt->inter_src, data);
}

static void
field_interpolation_src_tgt_get(struct field_interpolation * interpolation,
                                double ** data) {

   struct field_interpolation_src_tgt * inter_src_tgt;

   inter_src_tgt = (struct field_interpolation_src_tgt *)interpolation;

   inter_src_tgt->inter_tgt->vtable->get(inter_src_tgt->inter_tgt, data);
}

static void
field_interpolation_src_tgt_delete(struct field_interpolation * interpolation) {

   struct field_interpolation_src_tgt * inter_src_tgt;

   inter_src_tgt = (struct field_interpolation_src_tgt *)interpolation;

   inter_src_tgt->inter_src->vtable->delete(inter_src_tgt->inter_src);
   inter_src_tgt->inter_tgt->vtable->delete(inter_src_tgt->inter_tgt);
   free(interpolation);
}
