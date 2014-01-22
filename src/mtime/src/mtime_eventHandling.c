/**
 * @file mtime_eventHandling.c
 *
 * @brief Event-groups which contains a list of events.
 *
 * @author Luis Kornblueh, Rahul Sinha. MPIM.
 * @date March 2013
 *
 * @note
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <sys/time.h>
#include <unistd.h>

#include "mtime_eventHandling.h"

#include "mtime_date.h"
#include "mtime_time.h"
#include "mtime_datetime.h"
#include "mtime_timedelta.h"
#include "mtime_eventList.h"
#include "mtime_iso8601.h"


/* Local static functions. */
static
struct _datetime*
getEventFirstTriggerDateTime(struct _datetime*, struct _timedelta*, struct _datetime*, struct _datetime*);

// The IDs are unique only when they are live. Once a group/event has been deleted, the IDs will be reused.
// Currently, the IDs are generated but not used.
static int64_t EVENTGROUPID = 0;
static int64_t EVENTID = 0;


/**
 * @brief Construct new event-Group using a string.
 *
 * @param  egn
 *         A pointer to char. This string contains the name of event group.
 *
 * @return eg
 *         A pointer to a initialized event-Group. 
 *
 */

struct _eventGroup*
newEventGroup(const char* egn)
{
if ((egn != NULL) && (getCalendarType()))
{
  struct _eventGroup* eg = (struct _eventGroup*)calloc(1,sizeof(struct _eventGroup));
  if (eg == NULL)
    return NULL ;

  /* Copy Group name. */
  eg->eventGroupName = (char*)calloc(MAX_GROUPNAME_STR_LEN,sizeof(char));
  if (eg->eventGroupName == NULL )
    {
      free(eg);
      eg = NULL;
      return NULL ;
    }
  strncpy(eg->eventGroupName, egn, MAX_GROUPNAME_STR_LEN-1);
  eg->eventGroupName[MAX_GROUPNAME_STR_LEN - 1] = '\0';

  /* Generate eventGroupId. */
  EVENTGROUPID = EVENTGROUPID + 1;
  eg->eventGroupId = EVENTGROUPID;

  /* Initialize a NULL pointer. Stores a List of events associated with 'this' Event Group. */
  eg->rootEvent = NULL;

  return eg;
}
else
  return NULL;
}


/**
 * @brief Destructor of EventGroup.
 *
 * @param  eg
 *         A pointer to struct _eventGroup. eg is deallocated.
 */

void
deallocateEventGroup(struct _eventGroup* eg)
{
  if (eg != NULL )
    {
      EVENTGROUPID = EVENTGROUPID - 1;

      if(eg->eventGroupName)
        {
          free(eg->eventGroupName);
          eg->eventGroupName = NULL;
        }

      /* Deallocate all events in the list. */
      deallocateEventsInGroup(eg);

      free(eg);
      eg = NULL;
    }
}


/**
 * @brief Add new event to an eventgroup.
 *
 * @param  e
 *         A pointer to struct _event. The event to be added.
 *
 * @param  eg
 *         A pointer to struct _eventGroup. The eventGroup where the event is added.
 *
 * @return bool
 *         true/false indicating success or failure of addition.
 */

bool
addNewEventToEventGroup(struct _event* e, struct _eventGroup* eg)
{
  if ((e != NULL) && (eg != NULL))
    return addNewEventToGroup(e,eg);
  else
    return false;
}


/**
 * @brief Remove event from eventgroup. CRITICAL: Also, deallocate the event.
 *
 * @param  en
 *         A pointer to char. The name of event to be removed.
 *
 * @param  eg
 *         A pointer to struct _eventGroup. The eventGroup to which this event belongs.
 *
 * @return bool
 *         true/false indicating success or failure of removal.
 */

bool
removeEventFromEventGroup(char* en, struct _eventGroup* eg)
{
  if ((en != NULL )&& (eg != NULL) )
    return removeEventWithNameFromGroup(en,eg);
  else
    return false;
}

int64_t
getEventGroupId(struct _eventGroup* eg)
{
  if (eg != NULL)
    return eg->eventGroupId;
  else
    return 0;
}

char*
getEventGroupName(struct _eventGroup* eg, char* gname)
{
  if ((eg != NULL) && (gname != NULL))
    {
      strncpy(gname,eg->eventGroupName,MAX_GROUPNAME_STR_LEN);
      return gname;
    }
  else
    return NULL;
}

struct _event*
getEventGroupRootEvent(struct _eventGroup* eg)
{
  if (eg != NULL)
    return eg->rootEvent;
  else
    return NULL;
}


  /**
   * @brief Construct new event using strings.
   *
   * To initialize an event, the event name and event interval must be specified. The reference date 
   * (also known as the anchor-date), start date and event last date are optional. If first date is not
   * specified, first date is initialized as 0-01-01T00:00:00.000. If reference date is not specified, first date 
   * is copied to reference date. If event last date is not defined, it is left as NULL and is logically equivalent 
   * to Infinity.
   *
   * Notice that events trigger every _eventReferenceDT + Integral multiple of _eventInterval strictly in [_eventFirstDT,_eventLastDT].
   *
   * @param  _en
   *         A pointer to char. This string contains the name of event.
   * @param  _eventReferenceDT
   *         A pointer to char. This string contains the First Reference date also called anchor date. 
   *         This can be NULL, but if defined acts as the true starting datetime overriding e->eventFirstDateTime.
   * @param  _eventFirstDT
   *         A pointer to char. This string contains the Starting datetime. This must be defined for every Event.
   * @param  _eventLastDT
   *         A pointer to char. This string contains the Ending datetime.
   *         This can be NULL. If defined, events will not trigger beyond this point.
   * @param  _eventInterval
   *         A pointer to char. This string contains the timestep. This must be defined for every event.
   * @return e
   *         A pointer to an initialized event. 
   *
   */

struct _event*
newEvent(const char* _en, const char* _eventReferenceDT, const char* _eventFirstDT, const char* _eventLastDT, const char* _eventInterval)
{
  if ((_en != NULL) &&  (_eventInterval != NULL) && getCalendarType())
  {
  struct _event* e = (struct _event*)calloc(1,sizeof(struct _event));
  if (e == NULL )
    return NULL;

  /* Initialize a null pointer. Connectes to the 'next' event in the list of Events in an Event Group.  */
  e->nextEventInGroup = NULL;

  /* Copy event name. */
  e->eventName = (char*)calloc(MAX_EVENTNAME_STR_LEN,sizeof(char));
  if (e->eventName == NULL )
    goto cleanup_and_exit;
  strncpy(e->eventName, _en, MAX_EVENTNAME_STR_LEN-1);
  e->eventName[MAX_EVENTNAME_STR_LEN - 1] = '\0';

  /* Generate eventId. */
  EVENTID = EVENTID + 1;
  e->eventId = EVENTID;

  /* Start Date. */
  if (_eventFirstDT)
    e->eventFirstDateTime = newDateTime(_eventFirstDT);
  else
    e->eventFirstDateTime = newDateTime(initDummyDTString); // Default start date = "0-01-01T00:00:00.000".

  if (e->eventFirstDateTime == NULL )
    goto cleanup_and_exit;


  /* Anchor date. */
  if (_eventReferenceDT)
      e->eventReferenceDateTime = newDateTime(_eventReferenceDT);
  else
      e->eventReferenceDateTime = constructAndCopyDateTime(e->eventFirstDateTime); // If Anchor date is not defined, Anchor Date = First Date.

   if (e->eventReferenceDateTime == NULL )
     goto cleanup_and_exit;


  /* Last date. */
  if (_eventLastDT)
    {
      e->eventLastDateTime = newDateTime(_eventLastDT);
      if (e->eventLastDateTime == NULL )
        goto cleanup_and_exit;
    }
  else
    {
      e->eventLastDateTime = NULL; // Logically equivalent to Inf.
    } 


  /* _eventInterval must be defined. */
  e->eventInterval = newTimeDelta(_eventInterval);
  if (e->eventInterval == NULL)
    goto cleanup_and_exit;


  /* Initialize with 'some'(arbitrary) value. TODO on Luis: Is this ok? */
  e->triggeredPreviousEventDateTime = newDateTime(initDummyDTString);
  if (e->triggeredPreviousEventDateTime == NULL)
    goto cleanup_and_exit;

  /* allocate space and initialize with 'some' value. */
  e->triggerNextEventDateTime = newDateTime(initDummyDTString);
  /* triggerNextEventDateTime holds the DateTime when an event should be triggered subjectively (i.e assuming real time starts at -Inf and moves fwd.)
     At init (right now), triggerNextEventDateTime stores the DateTime of First-Ever trigger. 
     Events trigger at e->eventReferenceDateTime + N*e->eventInterval where N is a positive, negative or zero integer.
     Hence, first trigger happens at the nearest possible trigger >= e->eventFirstDateTime. */
  if (!getEventFirstTriggerDateTime(e->eventFirstDateTime, e->eventInterval, e->eventReferenceDateTime, e->triggerNextEventDateTime))
    goto cleanup_and_exit;

  /* Init the Flags. */
  e->triggerCurrentEvent 	= false;
  e->nextEventIsFirst 		= true;

  e->eventisFirstInDay 		= false;
  e->eventisFirstInMonth 	= false;
  e->eventisFirstInYear 	= false;
  e->eventisLastInDay 		= false;
  e->eventisLastInMonth  	= false;
  e->eventisLastInYear 		= false;

  return e;

  cleanup_and_exit:
		if (e)
		  {
		    if (e->eventName)
		      {
			free(e->eventName);
			e->eventName = NULL;
		      }
		    deallocateDateTime(e->eventReferenceDateTime);
		    e->eventReferenceDateTime = NULL;
		    deallocateDateTime(e->eventFirstDateTime);
		    e->eventFirstDateTime = NULL;
		    deallocateDateTime(e->eventLastDateTime);
		    e->eventLastDateTime = NULL;
		    deallocateTimeDelta(e->eventInterval);
		    e->eventInterval = NULL;
		    deallocateDateTime(e->triggeredPreviousEventDateTime);
		    e->triggeredPreviousEventDateTime = NULL;
                    deallocateDateTime(e->triggerNextEventDateTime);
                    e->triggerNextEventDateTime = NULL;
		    free(e);
		    e = NULL;
		  }
		return NULL ;
  }
  else
    return NULL;
}


  /**
   * @brief Construct new event using data-types.
   *
   * To initialize an event, the event name and event interval must be specified. The reference date 
   * (also known as the anchor-date), start date and event last date are optional. If first date is not
   * specified, first date is initialized as 0-01-01T00:00:00.000. If reference date is not specified, first date 
   * is copied to reference date. If event last date is not defined, it is left as NULL and is logically equivalent 
   * to Infinity.
   *
   * Notice that events trigger every _eventReferenceDT + Integral multiple of _eventInterval strictly in [_eventFirstDT,_eventLastDT].
   *
   * @param  _en
   *         A pointer to char. This string contains the name of event.
   * @param  _eventReferenceDT
   *         A pointer to struct _datetime. This pointer contains the First Reference date also called anchor date. 
   *         This can be NULL, but if defined acts as the true starting datetime overriding e->eventFirstDateTime.
   * @param  _eventFirstDT
   *         A pointer to struct _datetime. This pointer contains the Starting datetime. This must be defined for every Event.
   * @param  _eventLastDT
   *         A pointer to struct _datetime. This pointer contains the Ending datetime.
   *         This can be NULL. If defined, events will not trigger beyond this point.
   * @param  _eventInterval
   *         A pointer to struct _timedelta. This pointer contains the timestep. This must be defined for every event.
   * @return e
   *         A pointer to an initialized event. 
   *
   */

struct _event*
newEventWithDataType(const char* _en, struct _datetime* _eventReferenceDT, struct _datetime* _eventFirstDT, struct _datetime* _eventLastDT, struct _timedelta* _eventInterval)
{
  if ((_en != NULL) &&  (_eventInterval != NULL) && getCalendarType())
  {
  struct _event* e = (struct _event*)calloc(1,sizeof(struct _event));
  if (e == NULL )
    return NULL;

  /* Initialize a null pointer. Connectes to the 'next' event in the list of Events in an Event Group.  */
  e->nextEventInGroup = NULL;

  /* Copy event name. */
  e->eventName = (char*)calloc(MAX_EVENTNAME_STR_LEN,sizeof(char));
  if (e->eventName == NULL )
    goto cleanup_and_exit;
  strncpy(e->eventName, _en, MAX_EVENTNAME_STR_LEN-1);
  e->eventName[MAX_EVENTNAME_STR_LEN - 1] = '\0';

  /* Generate eventId. */
  EVENTID = EVENTID + 1;
  e->eventId = EVENTID;

  /* Start Date. */
  if (_eventFirstDT)
    e->eventFirstDateTime = constructAndCopyDateTime(_eventFirstDT);
  else
    e->eventFirstDateTime = newDateTime(initDummyDTString); // Default start date = "0-01-01T00:00:00.000".

  if (e->eventFirstDateTime == NULL )
    goto cleanup_and_exit;


  /* Anchor date. */
  if (_eventReferenceDT)
      e->eventReferenceDateTime = constructAndCopyDateTime(_eventReferenceDT);
  else
      e->eventReferenceDateTime = constructAndCopyDateTime(e->eventFirstDateTime); // If Anchor date is not defined, Anchor Date = First Date.

   if (e->eventReferenceDateTime == NULL )
     goto cleanup_and_exit;


  /* Last date. */
  if (_eventLastDT)
      e->eventLastDateTime = constructAndCopyDateTime(_eventLastDT);
  else
      e->eventLastDateTime = NULL; // Logically equivalent to Inf.


  /* _eventInterval must be defined. */
  e->eventInterval = constructAndCopyTimeDelta(_eventInterval);
  if (e->eventInterval == NULL)
    goto cleanup_and_exit;


  /* Initialize with 'some'(arbitrary) value. TODO on Luis: Is this ok? */
  e->triggeredPreviousEventDateTime = newDateTime(initDummyDTString);
  if (e->triggeredPreviousEventDateTime == NULL)
    goto cleanup_and_exit;

  /* allocate space and initialize with 'some' value. */
  e->triggerNextEventDateTime = newDateTime(initDummyDTString);
  /* triggerNextEventDateTime holds the DateTime when an event should be triggered subjectively (i.e assuming real time starts at -Inf and moves fwd.)
     At init (right now), triggerNextEventDateTime stores the DateTime of First-Ever trigger. 
     Events trigger at e->eventReferenceDateTime + N*e->eventInterval where N is a positive, negative or zero integer.
     Hence, first trigger happens at the nearest possible trigger >= e->eventFirstDateTime. */
  if (!getEventFirstTriggerDateTime(e->eventFirstDateTime, e->eventInterval, e->eventReferenceDateTime, e->triggerNextEventDateTime))
    goto cleanup_and_exit;

  /* Init the Flags. */
  e->triggerCurrentEvent 	= false;
  e->nextEventIsFirst 		= true;

  e->eventisFirstInDay 		= false;
  e->eventisFirstInMonth 	= false;
  e->eventisFirstInYear 	= false;
  e->eventisLastInDay 		= false;
  e->eventisLastInMonth  	= false;
  e->eventisLastInYear 		= false;

  return e;

  cleanup_and_exit:
		if (e)
		  {
		    if (e->eventName)
		      {
			free(e->eventName);
			e->eventName = NULL;
		      }
		    deallocateDateTime(e->eventReferenceDateTime);
		    e->eventReferenceDateTime = NULL;
		    deallocateDateTime(e->eventFirstDateTime);
		    e->eventFirstDateTime = NULL;
		    deallocateDateTime(e->eventLastDateTime);
		    e->eventLastDateTime = NULL;
		    deallocateTimeDelta(e->eventInterval);
		    e->eventInterval = NULL;
		    deallocateDateTime(e->triggeredPreviousEventDateTime);
		    e->triggeredPreviousEventDateTime = NULL;
                    deallocateDateTime(e->triggerNextEventDateTime);
                    e->triggerNextEventDateTime = NULL;
		    free(e);
		    e = NULL;
		  }
		return NULL ;
  }
  else
    return NULL;
}


/**
 * @brief Destructor of Event.
 *
 * @param  e
 *         A pointer to struct _event. e is deallocated.
 */

void
deallocateEvent(struct _event* e)
{
  if (e != NULL )
    {
      EVENTID = EVENTID - 1;

      if(e->eventName)
        {
          free(e->eventName);
          e->eventName = NULL;
       }

      deallocateDateTime(e->eventReferenceDateTime);
      deallocateDateTime(e->eventFirstDateTime);
      deallocateDateTime(e->eventLastDateTime);
      deallocateDateTime(e->triggerNextEventDateTime);
      deallocateDateTime(e->triggeredPreviousEventDateTime);

      deallocateTimeDelta(e->eventInterval);

      /* Warning: Do not free the NextEventInGroup. That's not your job. */
      e->nextEventInGroup = NULL;

      free(e);
      e = NULL;
    }
}


/* INTERNAL FUNCTION. */
static 
compare_return_val
isTriggerTimeInRange(struct _datetime* current_dt, struct _datetime* triggerNextEventDateTime, struct _timedelta* alloweddelta)
{
  int cmp_val_flag = -128;

  /* If alloweddelta is defined, return the status of current_dt vis-a-vis trigger time +/- allowed delta.  */
  if(alloweddelta && (alloweddelta->sign == '+'))
    {
      int upper_val_flag = -128;
      int lower_val_flag = -128;

      struct _datetime *dt_upperbound              = newDateTime(initDummyDTString);
      struct _datetime *dt_lowerbound              = newDateTime(initDummyDTString);
      struct _timedelta *td_alloweddelta_substract = constructAndCopyTimeDelta(alloweddelta);
      td_alloweddelta_substract->sign = '-'; /* Change sign to obtain substraction. */
 
      upper_val_flag = compareDatetime(current_dt,addTimeDeltaToDateTime(triggerNextEventDateTime,alloweddelta,dt_upperbound));
      lower_val_flag = compareDatetime(current_dt,addTimeDeltaToDateTime(triggerNextEventDateTime,td_alloweddelta_substract,dt_lowerbound));

      if ( 
           (upper_val_flag == less_than || upper_val_flag == equal_to)
           &&
           (lower_val_flag == greater_than || lower_val_flag == equal_to)
         )
        {
          cmp_val_flag = equal_to;
        }
      else if (upper_val_flag == greater_than)
        {
          cmp_val_flag = greater_than;
        }
      else if (lower_val_flag == less_than)
        {
          cmp_val_flag = less_than;
        }

      //Cleaup.
      deallocateDateTime(dt_upperbound);
      deallocateDateTime(dt_lowerbound);
      deallocateTimeDelta(td_alloweddelta_substract); 
    }
  else /* If alloweddelta is not defined or is malformed (negative sign is not permitted), return as normal (follow exact match for equal).  */
    {
      cmp_val_flag = compareDatetime(current_dt,triggerNextEventDateTime);
    }
   
  return cmp_val_flag;
}


/**
 * @brief Check if this event is active by comparing event's trigger time with current_dt.
 *
 *        The current_dt must EXACTLY match event's trigger time. The lib has no builtin clock but relies on isCurrentEventActive(.) 
 *        being called (polled) from the application at fixed interals.
 *
 * @param  event
 *         A pointer to struct _event. This is the event being tested.
 *
 * @param  current_dt
 *         A pointer to struct _datetime. This is the 'current' datetime of the system.
 *
 * @return bool
 *         true/false indicating if the event is active.
 */

bool
isCurrentEventActive(struct _event* event, struct _datetime* current_dt, struct _timedelta* allowedtimedeltadelta_buffer)
{
  if ((event != NULL ) && (current_dt != NULL) ){

  /* If current_dt is not in trigger range, exit. */
  if (compareDatetime(current_dt,event->eventFirstDateTime) == less_than)
    return false;
  /* If last date is defined, check if current_dt is ahead of event->eventLastDateTime. Return on false. 
     Note: !(event->triggerCurrentEvent) helps execute rest of the function one-more-time after the final event trigger and thus clear all flags. */
  if (event->eventLastDateTime && (compareDatetime(current_dt,event->eventLastDateTime) == greater_than) && !(event->triggerCurrentEvent))
    return false;


  int cmp_val_flag = -128;

  /* In case the current_dt starts ahead of event->triggerNextEventDateTime, we need to update the event->triggerNextEventDateTime 
     to the next possible trigger time or else the events will never trigger. */
  if (
       (event->nextEventIsFirst)
       &&
       (isTriggerTimeInRange(current_dt, event->triggerNextEventDateTime, allowedtimedeltadelta_buffer) == greater_than)
     )
       {
             struct _timedelta* modulo_td = newTimeDelta(initDummyTDString);
             /* Get the first trigger time and update. */
             moduloTimeDeltaFromDateTime(event->triggerNextEventDateTime, event->eventInterval, current_dt, modulo_td);
             addTimeDeltaToDateTime(current_dt,modulo_td,event->triggerNextEventDateTime);
             /* Cleanup. */
             deallocateTimeDelta(modulo_td);
       }


  /* Check if trigger time is now. */
  if(isTriggerTimeInRange(current_dt, event->triggerNextEventDateTime, allowedtimedeltadelta_buffer) == equal_to)
    {
      /* If current Datetime is equal to next trigger datetime, Event is active. */


      /* If the event being triggred is the first event to be triggered, it is all of FirstIn*  */
      /* If previous triggered event had a different day/month/year, this event must be FirstIn* */
      if( (event->nextEventIsFirst == true) || (iseventNextInNextDays(event) == true))
	{
	  event->eventisFirstInDay = true;
	}
      if( (event->nextEventIsFirst == true)  || (iseventNextInNextMonths(event) == true))
	{
	  event->eventisFirstInMonth = true;
	}
      if( (event->nextEventIsFirst == true)  || (iseventNextInNextYears(event) == true))
	{
	  event->eventisFirstInYear = true;
	}

      struct _datetime* tmp_dt = newDateTime(initDummyDTString);
      /* Set previous-triggered-datetime to now. */
      replaceDatetime(event->triggerNextEventDateTime, event->triggeredPreviousEventDateTime);
      /* Set the new next-trigger datetime. If eventLastDateTime is defined, then update should not happen
         if current_dt + eventInterval > eventLastDateTime */
      if ( 
            !( event->eventLastDateTime 
               && 
               ( 
                 ( cmp_val_flag = isTriggerTimeInRange ( addTimeDeltaToDateTime(current_dt, event->eventInterval,tmp_dt), 
                                                         event->eventLastDateTime, 
                                                         allowedtimedeltadelta_buffer
                                                       )
                 ) == greater_than 
               )
             )
         ) 
        {
          addTimeDeltaToDateTime(event->triggerNextEventDateTime,event->eventInterval,event->triggerNextEventDateTime);
        }
      deallocateDateTime(tmp_dt); // Cleanup.

      /* Set event.*/
      event->triggerCurrentEvent = true;      


      /* If the future event (not the current event being triggered) has a different day/month/year, current event must be LastIn*.
         Notice that triggerNextEventDateTime is now the FUTURE event after the update above. */
      if(
	      (	event->eventLastDateTime 
		&& 
		(cmp_val_flag == greater_than)
	      ) 
	      || 
	      (iseventNextInNextDays(event) == true)
        )
	{
	  event->eventisLastInDay = true;
	}
      
      if(
              ( event->eventLastDateTime 
                && 
                (cmp_val_flag == greater_than)
              )
              ||
              (iseventNextInNextMonths(event) == true))
	{
	  event->eventisLastInMonth = true;
	}

      if(
              ( event->eventLastDateTime 
                && 
                (cmp_val_flag == greater_than)
              )
              || 
              (iseventNextInNextYears(event) == true))
	{
	  event->eventisLastInYear = true;
	}

      /* Reset indicating this is no longer true. */
      event->nextEventIsFirst = false;

      return true;
    }
  else if (event->triggerCurrentEvent == true)
    {
      /* This is the next iteration after event was set in last call. Reset event. Return false. */
      event->triggerCurrentEvent 	= false;

      /* Reset all the flags. */
      event->eventisFirstInDay 		= false;
      event->eventisFirstInMonth 	= false;
      event->eventisFirstInYear 	= false;
      event->eventisLastInDay 		= false;
      event->eventisLastInMonth	 	= false;
      event->eventisLastInYear 		= false;
    }

  return false;
}
else
  return false;
}


/* Is next event in next day(s) of previous event. */
bool
iseventNextInNextDays(struct _event* e)
{
  if( e != NULL )
    {
      bool ret = false;

      struct _date* d_next = newDate(initDummyDString);
      struct _date* d_prev = newDate(initDummyDString);
      d_next = convertDateTimeToDate(e->triggerNextEventDateTime,d_next);
      d_prev = convertDateTimeToDate(e->triggeredPreviousEventDateTime,d_prev);

      if(compareDate(d_next,d_prev) == greater_than)
	{
	  ret = true;
	}
      else
	{
	  ret = false;
	}

      deallocateDate(d_next);
      deallocateDate(d_prev);

      return ret;
    }
  else
    return false;
}


/* Is next event in next month(s) of previous event. */
bool
iseventNextInNextMonths(struct _event* e)
{
  if( e != NULL )
    {
      bool ret = false;

      struct _date* d_next = newDate(initDummyDString);
      struct _date* d_prev = newDate(initDummyDString);
      d_next = convertDateTimeToDate(e->triggerNextEventDateTime,d_next);
      d_prev = convertDateTimeToDate(e->triggeredPreviousEventDateTime,d_prev);

      d_next->day = 1;
      d_prev->day = 1;

      if(compareDate(d_next,d_prev) == greater_than)
	{
	  ret = true;
	}
      else
	{
	  ret = false;
	}

      deallocateDate(d_next);
      deallocateDate(d_prev);

      return ret;
    }
  else
    return false;
}

/* Is next event in next year(s) of previous event. */
bool
iseventNextInNextYears(struct _event* e)
{
  if( e != NULL )
    {
      bool ret = false;

      struct _date* d_next = newDate(initDummyDString);
      struct _date* d_prev = newDate(initDummyDString);
      d_next = convertDateTimeToDate(e->triggerNextEventDateTime,d_next);
      d_prev = convertDateTimeToDate(e->triggeredPreviousEventDateTime,d_prev);

      d_next->day = 1;
      d_next->month = 1;
      
      d_prev->day = 1;
      d_prev->month = 1;


      if(compareDate(d_next,d_prev) == greater_than)
	{
	  ret = true;
	}
      else
      {
	ret = false;
      }

      deallocateDate(d_next);
      deallocateDate(d_prev);

      return ret;
    }
  else
    return false;
}


/**
 * @brief Get Event as a string.
 *
 * @param  e
 *         A pointer to struct _event. The event to be converted to string.
 *
 * @param  string
 *         A pointer to char. String where event is to be written.
 *
 * @return string
 *         A pointer to the string containing event description.
 */
//TODO on Luis. Exact format.
char*
eventToString(struct _event* e, char* string)
{
  if ((e != NULL) && (string != NULL))
    {
      memset(string,'\0',MAX_EVENT_STR_LEN);
      if (e->eventName != NULL)
	{
      	  sprintf(string, "%s", e->eventName);
          return string;
	}
      else
	{  
	   //TODO.
	   ;
	}
      return NULL;
    }
  else
    return NULL;
}


/* Calculate the first trigger time. First trigger is the nearest allowed trigger time >= start_dt. 
   Triggers are allowd only ref_dt + N * timestep where N can be positive, negative or 0. */
static 
struct _datetime*
getEventFirstTriggerDateTime(struct _datetime* start_dt, struct _timedelta* timestep, struct _datetime* ref_dt, struct _datetime* first_trigger_dt)
{
  if ((start_dt != NULL) && (timestep != NULL) && (ref_dt != NULL) && (first_trigger_dt != NULL) ){
      
  struct _timedelta* timestep_bkw;
  struct _datetime* anchor = constructAndCopyDateTime(ref_dt);
      
  switch (compareDatetime(start_dt,ref_dt))
    { 
      case greater_than: /* start_dt > ref_dt */      

        /* Loop over: Start from ref and jump N*timestep to just exceed start date. */
        while(compareDatetime(addTimeDeltaToDateTime(anchor,timestep,anchor),start_dt) == less_than);
        break;

      case equal_to: /* start_dt == ref_dt */

        break;

      case less_than: /* start_dt < ref_dt */

        /* We need to jump backwards: Create a timestep replica and change the sign to negative to travel-back-in-time.  */
        timestep_bkw = constructAndCopyTimeDelta(timestep);
        timestep_bkw->sign = '-';
        /* Loop backwards (negative TD ensures add actually produces backward jump) */
        while(compareDatetime((anchor = addTimeDeltaToDateTime(anchor,timestep_bkw,anchor)),start_dt) == greater_than);
        /* Jumped one step too much? Move forward. */
        if( compareDatetime(anchor,start_dt) != equal_to )
          addTimeDeltaToDateTime(anchor,timestep,anchor);
        /* Cleanup. */
        deallocateTimeDelta(timestep_bkw);
        break;

      default:

        ; //Should never happen. Don't return NULL just yet as deallocateDateTime(anchor) still needs to be called.

    }

  /* Copy the contents to target. */
  replaceDatetime(anchor,first_trigger_dt);
  /* Cleanup. */
  deallocateDateTime(anchor);
  /* And return. */
  return first_trigger_dt;
  }
  else
    return NULL;
}


/**
  * @brief Get the Datetime when 'this' event will be triggered next.
  *
  * WARNING: The value returned is with-respect-to current_dt and not a true copy of triggerNextEventDateTime in the event data structure.
  *
  * @param  e
  *         A pointer to struct _event. This is the event being queried.
  *
  * @param  dt_return
  *         A pointer to struct _datetime. The next trigger datetime is copied here.
  *
  * @return dt_return
  *         A pointer to DateTime with next-trigger datetime.
  */

struct _datetime*
getTriggerNextEventAtDateTime(struct _event* e, struct _datetime* current_dt, struct _datetime* dt_return)
{
  if ((e != NULL) && (current_dt != NULL) && (dt_return != NULL))
    {
       /* If last date is defined, check if current_dt is ahead of event->eventLastDateTime. 
          Return on NULL indicating no future trigger event scheduled.*/
      if (e->eventLastDateTime && (compareDatetime(current_dt,e->eventLastDateTime) == greater_than))
        return NULL;

      /* This if should evaluate to false normally. The only occasion when it does not is if the 
         current_dt > triggerNextEventDateTime and isCurrentEventActive(.) has never been called  */
      if (
           (e->nextEventIsFirst)
           &&
           (compareDatetime(current_dt,e->triggerNextEventDateTime) == greater_than)
         )
        {
              struct _timedelta* modulo_td = newTimeDelta("PT00.000S");
              // Get the first trigger time and return (WARNING: Do not update e->triggerNextEventDateTime here!).
              moduloTimeDeltaFromDateTime(e->triggerNextEventDateTime, e->eventInterval, current_dt, modulo_td);
              addTimeDeltaToDateTime(current_dt,modulo_td,dt_return);
              // Cleanup. 
              deallocateTimeDelta(modulo_td);
              return dt_return;
        }
      // else ...
      dt_return = replaceDatetime(e->triggerNextEventDateTime, dt_return);
      return dt_return;
    } 
  else
    return NULL;
}

/**
  * @brief Get the Datetime when 'this' event was triggered last.
  *
  * @param  e
  *         A pointer to struct _event. This is the event being queried.
  *
  * @param  dt_return
  *         A pointer to struct _datetime. The last trigger datetime is copied here.
  *
  * @return dt_return
  *         A pointer to DT with previous-trigger datetime.
  */
/* NOTE: If the event was never tiggered, default value of 0-01-01T00:00:00.000 is returned. */
struct _datetime*
getTriggeredPreviousEventAtDateTime(struct _event* e, struct _datetime* dt_return)
{
  if ((e != NULL )&& (dt_return != NULL) )
    {
      /* No trigger ever happened? */
      if (e->nextEventIsFirst)
        return NULL; 

      replaceDatetime(e->triggeredPreviousEventDateTime, dt_return);
      return dt_return;
    }
  else
    return NULL;
}


struct _event*
getNextEventInGroup(struct _event* e)
{
  if (e != NULL)
    return e->nextEventInGroup;   
  else
    return NULL;
}

int64_t
getEventId(struct _event* e)
{
  if (e != NULL)
    return e->eventId;
  else
    return 0;
}

char*
getEventName(struct _event* e, char* ename)
{
  if ((e != NULL) && (ename != NULL))
    {
      strncpy(ename, e->eventName, MAX_EVENTNAME_STR_LEN-1);
      ename[MAX_EVENTNAME_STR_LEN] = '\0';
      return ename;
    }
  else
    return NULL;
}

struct _datetime*
getEventReferenceDateTime(struct _event* e)
{
  if (e != NULL)
    return e->eventReferenceDateTime;
  else
    return NULL;
}

struct _datetime*
getEventFirstDateTime(struct _event* e)
{
  if (e != NULL)
    return e->eventFirstDateTime;
  else
    return NULL;
}

struct _datetime*
getEventLastDateTime(struct _event* e)
{
  if (e != NULL)
    return e->eventLastDateTime;
  else
    return NULL;
}

struct _timedelta*
getEventInterval(struct _event* e)
{
  if (e != NULL)
    return e->eventInterval;
  else
    return NULL;
}

bool
getNextEventIsFirst(struct _event* e)
{
  if (e != NULL)
    return e->nextEventIsFirst;
  else
    return false;
}

bool
getEventisFirstInDay(struct _event* e)
{
  if (e != NULL)
    return e->eventisFirstInDay;
  else
    return false;
}

bool
getEventisFirstInMonth(struct _event* e)
{
  if (e != NULL)
    return e->eventisFirstInMonth;
  else
    return false;
}

bool
getEventisFirstInYear(struct _event* e)
{
  if (e != NULL)
    return e->eventisFirstInYear;
  else
    return false;
}

bool
getEventisLastInDay(struct _event* e)
{
  if (e != NULL)
    return e->eventisLastInDay;
  else
    return false;
}

bool
getEventisLastInMonth(struct _event* e)
{
  if (e != NULL)
    return e->eventisLastInMonth;
  else
    return false;
}

bool
getEventisLastInYear(struct _event* e)
{
  if (e != NULL)
    return e->eventisLastInYear;
  else
    return false;
}
