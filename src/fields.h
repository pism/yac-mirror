#ifndef FIELDS_H
#define FIELDS_H

#include "mask.h"
#include "points.h"
#include "domain.h"

// general coupling field struct

struct target {
  int source_rank;
  int source_list_len;
  int *source_list;
  int offset;
};

struct source {
  int target_rank;
  int source_list_len;
  int * source_list;
};

struct coupling_field {

   // general grid related information

   char * name;

   int global_field_id;

   int event_id;

   struct domain * domain;

   struct points ** points;
   struct mask ** masks;

   // data exchange

   int target_loc_size;
   int source_loc_size;

   struct target *target_locs;
   struct source *source_locs;

   // averaging and accumulation

   int accumulation_count;
   double * send_field_acc;

};

// initialisation of fields

void init_coupling_field(struct coupling_field * cpl_field, char * field_name,
                         struct domain * domain, struct points ** points,
                         struct mask ** masks);

// destruction of fields

void free_field(struct coupling_field * cpl_field);

#endif // FIELDS_H
