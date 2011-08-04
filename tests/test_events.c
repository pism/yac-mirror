#include <stdlib.h>
#include <stdio.h>
#include "event.h"

int main (void) {

  int id;

  int event_id[1];

  int delta_time;
  int time_step;
  int lag;

  struct timeFormat current;
  struct timeFormat final;

  int i;
  int action;

  /* -------------- Basic settings ---------------- */

  current.day    = 0;
  current.second = 0;

  final.day      = 30;
  final.second   = 0;

  /* --------------- First event ------------------ */

  event_init ( &id );

  event_id[0] = id;

  printf ("Event number %d \n", event_id[0]);

  delta_time = 100;
  time_step  = 10;
  lag        = 0;

  event_add ( id, delta_time, time_step, lag, current, final );

  /* --------------- Second event ----------------- */

  event_init ( &id );

  event_id[1] = id;

  printf ("Event number %d \n", event_id[1]);

  delta_time = 5000;
  time_step  = 1000;
  lag = 0;

  id = event_id[1];

  event_add ( id, delta_time, time_step, lag, current, final );

  /* --------------- Check what's inside ---------- */

  id = event_id[0];

  for ( i = 0; i < 100; i++ ) {
    action = event_check ( id );
    printf ("event check no %d returns action %d \n", i, action);
  }

}

