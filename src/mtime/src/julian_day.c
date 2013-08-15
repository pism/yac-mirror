/**
 * @file julian_day.c
 *
 * @brief Julian Day Calendar and some operations supported on julian dates.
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
#include <inttypes.h>



#include"julian_day.h"

/**
 * @brief Construct new Julian-Date object.
 *
 * @param  _day
 *         An "int64_t" value denoting the Day part of JD.
 * @param  _ms
 *         An "int64_t" value denoting the milli-second part of Date.
 * @return jd
 *         A pointer to a initialized Julian-Date object. 
 */

struct _julianday*
newJulianDay(int64_t _day, int64_t _ms)
{
  struct _julianday* jd = (struct _julianday *) malloc(sizeof(struct _julianday));
  if (jd == NULL )
    return NULL ;

  jd->day = _day;
  jd->ms = _ms;

  return jd;
}

/*! \cond PRIVATE */
/* Internal data structure. */
/* Create a new Julian Delta. */
struct _juliandelta*
newJulianDelta(char _sign, int64_t _day, int64_t _ms)
{
  struct _juliandelta* jd = (struct _juliandelta *) malloc(sizeof(struct _juliandelta));
  if (jd == NULL )
    return NULL ;

  jd->sign = _sign;
  jd->day = _day;
  jd->ms = _ms;

  return jd;
}
/*! \endcond */

/**
 * @brief Destructor of Julian-Date.
 *
 * @param  jd
 *         A pointer to struct _julianday. jd is deallocated.
 */

void
deallocateJulianDay(struct _julianday* jd)
{
  if (jd != NULL )
    {
      free(jd);
      jd = NULL;

      return;
    }
}


/*! \cond PRIVATE */
/*Internal function.*/
/* Destructor of JulianDelta.*/
void
deallocateJulianDelta(struct _juliandelta* jd)
{
  if (jd != NULL )
    {
      free(jd);
      jd = NULL;

      return;
    }
}

/* Internal Function. */
/* Add a lib defined julian delta to a Julian Day. */
struct _julianday*
addJulianDelta(struct _julianday* jd1, struct _juliandelta* jd2, struct _julianday* jd)
{
  if ((jd1 != NULL )&& (jd2 != NULL) && (jd != NULL) ){
  jd->day = jd1->day + jd2->day;
  jd->ms = jd1->ms + jd2->ms;

  if (jd->ms >= 86400000)
    {
      jd->day = jd->day + 1;
      jd->ms = jd->ms - 86400000;
    }
  return jd;
}
else
return NULL;
}

  /* Internal Function. */
  /* Substract a lib defined julian delta from a Julian Day. */

struct _julianday*
substractJulianDelta(struct _julianday* jd1, struct _juliandelta* jd2, struct _julianday* jd)
{
  if ((jd1 != NULL )&& (jd2 != NULL) && (jd != NULL) ){
  jd->day = jd1->day + jd2->day;
  jd->ms = jd1->ms + jd2->ms;

  if ( jd->ms < 0 )
    {
      jd->ms = 86400000 + jd->ms;
      jd->day = jd->day - 1;
    }

  return jd;
}
else
return NULL;
}

  /* Internal function. */
  /* Return jd1 >= jd2 */
bool
compareJulianDay(struct _julianday* jd1, struct _julianday* jd2)
{
  if (jd1->day > jd2->day)
    {
      return true;
    }
  else if (jd2->day > jd1->day)
    {
      return false;
    }
  else if (jd1->ms > jd2->ms)
    {
      return true;
    }
  else if (jd2->ms > jd1->ms)
    {
      return false;
    }
  else
    {
      return true;
    }
}
/*! \endcond */


/**
 * @brief Get the JulianDelta between two JulianDays as (jd1-jd2).
 *
 * @param  jd1
 *         A pointer to struct _julianday. 
 *
 * @param  jd2
 *         A pointer to struct _julianday.
 *
 * @param  jd
 *         A pointer to struct _juliandelta. Copy the result of (jd1 - jd2) in jd.
 *
 * @return jd
 *         A pointer to Juliandelta containing the result of substraction.
 */

struct _juliandelta*
substractJulianDay(struct _julianday* jd1, struct _julianday* jd2, struct _juliandelta* jd)
{
  if ((jd1 != NULL )&& (jd2 != NULL) && (jd != NULL) ){
  if ( compareJulianDay(jd1,jd2) == true )
    {
      /*JD1 >= JD2*/

      jd->sign = '+';
      jd->day = jd1->day - jd2->day;
      jd->ms = jd1->ms - jd2->ms;

      if(jd->ms < 0)
        {
          jd->ms = 86400000 + jd->ms;
          jd->day = jd->day - 1;
        }
    }
  else
    {
      /*  JD2 > JD1 */

      /*Recursive call with jd1 and jd2 switched and then negate the values.*/
      jd = substractJulianDay(jd2,jd1,jd);

      jd->sign = '-';
      jd->day = (-1)*jd->day;
      jd->ms = (-1)*jd->ms;
    }

  return jd;
}
else
return NULL;
}


/**
 * @brief Get Julian as a string.
 *
 * juliandayToString returns a string in Day.MS format.
 *
 * @param  jd
 *         A pointer to struct _julianday. The julian value to be converted to string.
 *
 * @param  toStr
 *         A pointer to char. String where julian value is to be written.
 *
 * @return toStr
 *         A pointer to the string containing julian value.
 */

char*
juliandayToString(struct _julianday* jd, char* toStr)
{
    if ((jd != NULL )&& ( toStr != NULL ) ){
        snprintf(toStr,MAX_JULIANDAY_STR_LEN,"%" PRIi64 ".%" PRIi64, jd->day, jd->ms );

	  return toStr;
    }
    else
      return NULL;
}

