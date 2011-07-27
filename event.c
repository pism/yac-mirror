#include <stdlib.h>
#include <stdio.h>
#include "utils.h"
#include "event.h"

void event_init_time ( struct event * event ) {

  event->julian.initial.day    = 0;
  event->julian.initial.second = 0;

  event->julian.final.day    = 0;
  event->julian.final.second = 0;

}

void event_init ( int * event_id ) {

  struct event * event;

  /* allocate memory for one event */

  event = malloc(1 * sizeof (*event));

  /* get a handle to the event */

  *event_id = pointer_to_unique_id(event);

  /* initialise the struct */

  event->is_initialised = 0;
  event->delta_time     = 0;
  event->time_step      = 0;
  event->elapsed_time   = 0;
  event->lag            = 0;

  event_init_time ( event );

  ++number_of_events;

}

void event_add ( int event_id,
                 int delta_time,
                 int time_step,
                 int lag ) {

  struct event * event;

  event = unique_id_to_pointer(event_id);

  /* check for free event handles is the existing list */

  if ( event->is_initialised != 0 ) {
    printf ("Event is not initialised. We have to stop.\n");
  }

  /* set the event */

  event->is_initialised = 1;

  if ( lag == 0 ) {

    event->delta_time     = delta_time;
    event->time_step      = time_step;
  }

  else {

    event->elapsed_time  = lag * time_step;
    event->lag           = lag;

  }

}


int event_check ( int event_id ) {

  struct event * event;

  int action;

  event = unique_id_to_pointer(event_id);

  event->elapsed_time = event->elapsed_time + event->time_step;

  if ( event->elapsed_time >= event->delta_time ) {
    action = 1;
    event->elapsed_time = 0;
  }
  else {
    action = 0;
  }

  return action;
}


