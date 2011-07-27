
struct julian_day {
  long day;
  long second;
};

struct interval {
  struct julian_day initial;
  struct julian_day final;
};


struct event {
  int is_initialised;
  int delta_time;
  int time_step;
  int elapsed_time;
  int lag;
  struct interval julian;
};

  int number_of_events;


void event_init ( int * event_id );

void event_add ( int event_id, int delta_time, int time_step, int lag );

int event_check ( int event_id );

void event_init_time ( struct event * event );
