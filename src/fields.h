#ifndef FIELDS_H
#define FIELDS_H

#include "utils.h"

// general coupling field struct

struct coupling_info {
  int time_operation;
  int lag;
};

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

  char const * field_name;
  int global_field_id;

  int event_id;

  int grid_id;
  int point_id;
  int mask_id;
  int nbr_hor_points;
  int const nbr_bundles;

  // data exchange

  int target_loc_size;
  int source_loc_size;

  struct target *target_locs;
  struct source *source_locs;
  struct coupling_info coupling;

  // averaging and accumulation

  int accumulation_count;
  double * send_field_acc;

};

// initialisation of fields

void init_coupling_field(struct coupling_field * cpl_field);

// destruction of fields

void free_field(struct coupling_field * cpl_field);
#endif // FIELDS_H
