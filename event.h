
struct timeFormat {
  long day;
  long second;
};

struct timeStruct {
  struct timeFormat current;
  struct timeFormat initial;
  struct timeFormat final;
};

struct event {
  int is_initialised;
  int delta_time;
  int time_step;
  int elapsed_time;
  int lag;
  struct timeStruct julian;
};

  int number_of_events;

/* Initialse the time for each event
   ---------------------------------------- */

void event_init_time ( struct event * event );

/* Add days and seconds to the current time
   ----------------------------------------  */

void event_add_time  ( struct event * event, struct timeFormat addtime );

/* Initialise an event
   ----------------------------------------- */

void event_init ( int * event_id );

/* Fill in the information for an event
   ----------------------------------------  */

void event_add ( int event_id, int delta_time, int time_step, int lag );

/* Check for an event
   ----------------------------------------  */

int event_check ( int event_id );

