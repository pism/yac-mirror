#include <stdlib.h>
#include "event.h"
#include "utils.h"
#include "fields.h"

void init_coupling_field ( struct coupling_field * cpl_field ) {

  struct timeFormat current;
  struct timeFormat final;

  int delta_time;
  int time_step;
  int lag;

  enum reduction_type time_operation;

  int event_id;

  unsigned int id = hash(cpl_field->name);

  cpl_field->global_field_id = (int) id;

  cpl_field->point_ids      = NULL;
  cpl_field->mask_ids       = NULL;

  cpl_field->send_field_acc = NULL;
  cpl_field->source_locs    = NULL;
  cpl_field->target_locs    = NULL;

  cpl_field->target_loc_size = 0;
  cpl_field->source_loc_size = 0;

  cpl_field->accumulation_count = 0;

  /* -------------- Basic settings ----------------

        Get these values from an input file

     ----------------------------------------------

  */

  current.day    = 0;
  current.second = 0;

  final.day      = 30;
  final.second   = 0;

  delta_time = 100;
  time_step  = 10;
  lag        = 0;
  time_operation = AVERAGE;

  event_init ( &event_id );
  cpl_field->event_id = event_id;

  event_add ( event_id, delta_time, time_step, lag, time_operation, current, final );

}

void free_field(struct coupling_field * cpl_field) {

  cpl_field->global_field_id = -1;

  cpl_field->send_field_acc = NULL;
  cpl_field->source_locs    = NULL;
  cpl_field->target_locs    = NULL;

  cpl_field->target_loc_size = 0;
  cpl_field->source_loc_size = 0;

  cpl_field->accumulation_count = 0;

  if (cpl_field->send_field_acc != NULL) free(cpl_field->send_field_acc);
  if (cpl_field->source_locs    != NULL) free(cpl_field->source_locs);
  if (cpl_field->target_locs    != NULL) free(cpl_field->target_locs);

}
