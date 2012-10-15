#ifndef EVENT_H
#define EVENT_H

/** \example test_events.c
 * This show how to work with events.
 */

/** \file event.h
  * \brief Structs and interfaces to handle events
  *
  *        Event are defined based on the user input to trigger actions
  *        for sending and receiving data (put and get action) during the
  *        data exchange of (interpolated) fields.
 **/

enum action_type {
  NONE       = 0,
  COUPLING   = 1,
  RESTART    = 2,
  CHECKPOINT = 3,
};

enum reduction_type {
  INSTANT    = 0,
  ACCUMULATE = 1,
  AVERAGE    = 2,
};

struct timeFormat {
  long day;
  long second;
};

struct timeStruct {
  struct timeFormat current;
  struct timeFormat final;
};

struct event {
  int is_set;
  int delta_time;
  int time_step;
  int elapsed_time;
  int lag;
  struct timeStruct julian;
  enum reduction_type time_operation;
  enum action_type action;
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

/* Delete an event
   ----------------------------------------- */

void event_free ( int event_id );

/* Fill in the information for an event
   ----------------------------------------  */

void event_add ( int event_id,
                 int delta_time,
                 int time_step,
                 int lag, 
                 enum reduction_type time_operation, 
                 struct timeFormat current,
                 struct timeFormat final );

/* Check for an event
   ----------------------------------------  */

int event_check ( int event_id );

int get_event_lag ( int event_id );

int get_event_time_step ( int event_id );

int get_event_elapsed_time ( int event_id );

int get_event_delta_time ( int event_id );

int get_event_time_operation ( int event_id );

#endif
