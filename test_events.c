#include <stdlib.h>
#include <stdio.h>
#include "event.h"

int main (void) {

  int event_id;

  int delta_time;
  int time_step;
  int lag;

  event_init ( &event_id );

  printf ("Event number %d \n", event_id);

  delta_time = 100;
  time_step  = 10;
  lag        = 0;

  event_add ( event_id, delta_time, time_step, lag );

  event_init ( &event_id );

  printf ("Event number %d \n", event_id);

  delta_time = 50;
  time_step  = 10;
  lag = 0;

  event_add ( event_id, delta_time, time_step, lag );

}

