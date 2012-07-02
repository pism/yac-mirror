#ifndef FIELDS_H
#define FIELDS_H

/** \file fields.h
  * \brief Structs and interfaces to defined coupling fields
  *
  *        For the coupling fields several types of action have to be stored
  *        like the type of interpolation chosen by the user, the time operation
  *        and results from the search.
 **/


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

   // general field related information

   char * name;

   int local_comp_id;

   int global_comp_id;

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
                         const int local_comp_id,
                         struct domain * domain, struct points ** points,
                         struct mask ** masks);

// destruction of fields

void free_field(struct coupling_field * cpl_field);

#endif // FIELDS_H
