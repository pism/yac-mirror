
#line 1 "mtime_iso8601.rl"
/*! \cond PRIVATE */
/**
 * @brief ISO 8601_2004 complaint Time.
 *
 * @author Luis Kornblueh, Rahul Sinha. MPIM.
 * @date March 2013
 *
 * @note USAGE: Compile this rl file and generate iso8601.c file. 
	  Compile the iso8601.c file using gcc. iso8601.h file needs to be edited seperately. 
          match_found = 1 => DATE/DATETIME. match_found = 2 => Duration. Else non-compliant string and hence REJECT.
	  Due to application requirements, current implementation allows year in the range 2147483647 and -2147483648 only!
 */


#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdint.h>
#include <errno.h>
#include <stdbool.h>

#include "mtime_iso8601.h"

#define MAX_BUFFER_LENGTH 132

#define YEAR_UPPER_BOUND 2147483647
#define YEAR_LOWER_BOUND -2147483648

//#define SECOND_UPPER_BOUND 86399 

/* Allowed year range = 2147483647 TO -2147483648  */
bool RAISE_YEAR_OUT_OF_BOUND_EXCEPTION = false;

/* Allowed second max = 86399 */
bool RAISE_SECOND_UPPER_LIMIT_EXCEPTION = false;


#line 41 "mtime_iso8601.c"
static const char _date_machine_actions[] = {
	0, 1, 0, 1, 1, 1, 2, 1, 
	3, 1, 6, 1, 7, 1, 8, 1, 
	9, 1, 10, 1, 11, 1, 12, 1, 
	13, 1, 14, 1, 15, 1, 16, 1, 
	17, 1, 18, 2, 0, 12, 2, 3, 
	2, 3, 4, 0, 5
};

static const short _date_machine_key_offsets[] = {
	0, 0, 6, 10, 13, 20, 23, 25, 
	27, 29, 31, 33, 35, 37, 40, 42, 
	45, 48, 49, 51, 53, 55, 59, 61, 
	67, 69, 71, 73, 76, 79, 84, 88, 
	91, 98, 102, 111, 114, 116, 119, 121, 
	124, 126, 129, 134, 139, 148, 156, 164, 
	170, 171, 180, 186, 190, 193, 200, 209, 
	211, 215, 219, 221, 222, 229, 234, 241, 
	246, 251, 256, 259, 270, 279, 287, 291, 
	293, 297, 305, 311, 317, 320, 330, 336, 
	344, 354, 361, 370, 372, 376, 380, 382, 
	383, 392, 401, 403, 407, 411, 413, 418, 
	423, 434, 443, 452, 461, 469, 477, 477, 
	480
};

static const char _date_machine_trans_keys[] = {
	36, 43, 80, 112, 48, 57, 80, 112, 
	48, 57, 45, 48, 57, 32, 48, 49, 
	84, 116, 9, 13, 50, 48, 49, 48, 
	57, 10, 58, 48, 53, 48, 57, 10, 
	58, 48, 53, 48, 57, 10, 44, 46, 
	48, 57, 10, 48, 57, 10, 48, 57, 
	10, 48, 51, 49, 57, 10, 45, 48, 
	51, 49, 50, 49, 57, 10, 32, 84, 
	116, 9, 13, 48, 57, 48, 49, 48, 
	50, 45, 48, 57, 45, 48, 57, 45, 
	48, 49, 50, 57, 45, 48, 49, 57, 
	45, 48, 57, 45, 48, 51, 49, 50, 
	52, 57, 45, 48, 49, 57, 10, 32, 
	45, 84, 116, 9, 13, 48, 57, 50, 
	48, 49, 48, 57, 10, 48, 53, 48, 
	57, 10, 48, 53, 48, 51, 45, 48, 
	57, 45, 48, 49, 50, 57, 45, 48, 
	50, 51, 57, 10, 48, 49, 50, 51, 
	84, 116, 52, 57, 68, 77, 89, 100, 
	109, 121, 48, 57, 68, 77, 89, 100, 
	109, 121, 48, 57, 68, 89, 100, 121, 
	48, 57, 10, 10, 48, 49, 50, 51, 
	84, 116, 52, 57, 68, 77, 100, 109, 
	48, 57, 68, 77, 100, 109, 10, 84, 
	116, 50, 48, 49, 51, 53, 54, 57, 
	46, 72, 77, 83, 104, 109, 115, 48, 
	57, 48, 57, 83, 115, 48, 57, 83, 
	115, 48, 57, 83, 115, 10, 46, 72, 
	77, 83, 104, 109, 115, 10, 48, 53, 
	54, 57, 46, 77, 83, 109, 115, 48, 
	57, 46, 77, 83, 109, 115, 10, 48, 
	53, 54, 57, 46, 83, 115, 48, 57, 
	46, 83, 115, 46, 72, 77, 83, 104, 
	109, 115, 48, 51, 52, 57, 46, 72, 
	77, 83, 104, 109, 115, 48, 57, 10, 
	51, 84, 116, 48, 50, 52, 57, 68, 
	100, 48, 57, 68, 100, 68, 100, 48, 
	49, 68, 77, 100, 109, 48, 49, 50, 
	57, 68, 77, 100, 109, 48, 57, 68, 
	77, 100, 109, 48, 49, 10, 84, 116, 
	68, 77, 89, 100, 109, 121, 48, 49, 
	50, 57, 68, 89, 100, 121, 48, 57, 
	68, 77, 89, 100, 109, 121, 48, 57, 
	68, 77, 89, 100, 109, 121, 48, 49, 
	50, 57, 50, 48, 49, 51, 53, 54, 
	57, 46, 72, 77, 83, 104, 109, 115, 
	48, 57, 48, 57, 83, 115, 48, 57, 
	83, 115, 48, 57, 83, 115, 10, 46, 
	72, 77, 83, 104, 109, 115, 48, 57, 
	46, 72, 77, 83, 104, 109, 115, 48, 
	57, 48, 57, 83, 115, 48, 57, 83, 
	115, 48, 57, 83, 115, 10, 48, 53, 
	54, 57, 10, 48, 53, 54, 57, 46, 
	72, 77, 83, 104, 109, 115, 48, 51, 
	52, 57, 46, 72, 77, 83, 104, 109, 
	115, 48, 57, 46, 72, 77, 83, 104, 
	109, 115, 48, 57, 10, 48, 49, 50, 
	51, 84, 116, 52, 57, 48, 49, 50, 
	51, 84, 116, 52, 57, 48, 49, 50, 
	51, 84, 116, 52, 57, 50, 48, 49, 
	50, 48, 49, 0
};

static const char _date_machine_single_lengths[] = {
	0, 4, 2, 1, 5, 1, 0, 2, 
	0, 0, 2, 0, 0, 3, 0, 1, 
	1, 1, 0, 0, 2, 2, 0, 4, 
	0, 0, 0, 1, 1, 3, 2, 1, 
	3, 2, 5, 1, 0, 1, 0, 1, 
	0, 1, 1, 1, 7, 6, 6, 4, 
	1, 7, 4, 4, 3, 1, 7, 0, 
	2, 2, 2, 1, 7, 1, 5, 5, 
	1, 3, 3, 7, 7, 4, 2, 2, 
	2, 4, 4, 4, 3, 6, 4, 6, 
	6, 1, 7, 0, 2, 2, 2, 1, 
	7, 7, 0, 2, 2, 2, 1, 1, 
	7, 7, 7, 7, 6, 6, 0, 1, 
	1
};

static const char _date_machine_range_lengths[] = {
	0, 1, 1, 1, 1, 1, 1, 0, 
	1, 1, 0, 1, 1, 0, 1, 1, 
	1, 0, 1, 1, 0, 1, 1, 1, 
	1, 1, 1, 1, 1, 1, 1, 1, 
	2, 1, 2, 1, 1, 1, 1, 1, 
	1, 1, 2, 2, 1, 1, 1, 1, 
	0, 1, 1, 0, 0, 3, 1, 1, 
	1, 1, 0, 0, 0, 2, 1, 0, 
	2, 1, 0, 2, 1, 2, 1, 0, 
	1, 2, 1, 1, 0, 2, 1, 1, 
	2, 3, 1, 1, 1, 1, 0, 0, 
	1, 1, 1, 1, 1, 0, 2, 2, 
	2, 1, 1, 1, 1, 1, 0, 1, 
	1
};

static const short _date_machine_index_offsets[] = {
	0, 0, 6, 10, 13, 20, 23, 25, 
	28, 30, 32, 35, 37, 39, 43, 45, 
	48, 51, 53, 55, 57, 60, 64, 66, 
	72, 74, 76, 78, 81, 84, 89, 93, 
	96, 102, 106, 114, 117, 119, 122, 124, 
	127, 129, 132, 136, 140, 149, 157, 165, 
	171, 173, 182, 188, 193, 197, 202, 211, 
	213, 217, 221, 224, 226, 234, 238, 245, 
	251, 255, 260, 264, 274, 283, 290, 294, 
	297, 301, 308, 314, 320, 324, 333, 339, 
	347, 356, 361, 370, 372, 376, 380, 383, 
	385, 394, 403, 405, 409, 413, 416, 420, 
	424, 434, 443, 452, 461, 469, 477, 478, 
	481
};

static const char _date_machine_indicies[] = {
	0, 0, 3, 4, 2, 1, 5, 6, 
	2, 1, 7, 8, 1, 9, 10, 11, 
	9, 9, 9, 1, 13, 12, 1, 14, 
	1, 15, 16, 1, 17, 1, 18, 1, 
	15, 19, 1, 20, 1, 21, 1, 15, 
	22, 22, 1, 23, 1, 15, 24, 1, 
	15, 25, 1, 15, 1, 14, 1, 26, 
	1, 15, 27, 1, 28, 30, 29, 1, 
	31, 1, 32, 9, 9, 9, 9, 1, 
	31, 1, 31, 1, 26, 1, 7, 33, 
	1, 7, 34, 1, 7, 35, 36, 37, 
	1, 7, 37, 38, 1, 7, 37, 1, 
	7, 39, 41, 40, 37, 1, 7, 37, 
	42, 1, 44, 43, 7, 43, 43, 43, 
	37, 1, 46, 45, 1, 47, 1, 15, 
	48, 1, 49, 1, 15, 20, 1, 47, 
	1, 7, 42, 1, 7, 42, 37, 1, 
	7, 38, 37, 1, 50, 51, 52, 53, 
	54, 56, 57, 55, 1, 59, 60, 61, 
	59, 60, 61, 58, 1, 59, 60, 61, 
	59, 60, 61, 62, 1, 63, 61, 63, 
	61, 62, 1, 64, 1, 50, 65, 66, 
	67, 68, 57, 57, 69, 1, 71, 60, 
	71, 60, 70, 1, 71, 60, 71, 60, 
	1, 50, 57, 57, 1, 73, 72, 74, 
	75, 1, 76, 78, 79, 80, 78, 79, 
	80, 77, 1, 81, 1, 80, 80, 82, 
	1, 80, 80, 83, 1, 80, 80, 1, 
	50, 1, 76, 78, 79, 80, 78, 79, 
	80, 1, 50, 84, 85, 1, 76, 79, 
	80, 79, 80, 86, 1, 76, 79, 80, 
	79, 80, 1, 50, 87, 88, 1, 76, 
	80, 80, 89, 1, 76, 80, 80, 1, 
	76, 78, 79, 80, 78, 79, 80, 77, 
	86, 1, 76, 78, 79, 80, 78, 79, 
	80, 86, 1, 50, 91, 57, 57, 90, 
	92, 1, 71, 71, 93, 1, 71, 71, 
	1, 71, 71, 93, 1, 71, 60, 71, 
	60, 70, 93, 1, 71, 60, 71, 60, 
	93, 1, 71, 60, 71, 60, 93, 1, 
	94, 57, 57, 1, 59, 60, 61, 59, 
	60, 61, 58, 95, 1, 59, 61, 59, 
	61, 62, 1, 59, 60, 61, 59, 60, 
	61, 95, 1, 59, 60, 61, 59, 60, 
	61, 95, 62, 1, 97, 96, 98, 99, 
	1, 100, 102, 103, 104, 102, 103, 104, 
	101, 1, 105, 1, 104, 104, 106, 1, 
	104, 104, 107, 1, 104, 104, 1, 94, 
	1, 100, 102, 103, 104, 102, 103, 104, 
	108, 1, 109, 110, 111, 112, 110, 111, 
	112, 108, 1, 113, 1, 112, 112, 114, 
	1, 112, 112, 115, 1, 112, 112, 1, 
	94, 84, 85, 1, 94, 87, 88, 1, 
	100, 102, 103, 104, 102, 103, 104, 101, 
	116, 1, 100, 110, 103, 104, 110, 103, 
	104, 108, 1, 100, 102, 103, 104, 102, 
	103, 104, 116, 1, 50, 51, 52, 53, 
	54, 57, 56, 55, 1, 51, 52, 53, 
	54, 56, 57, 55, 1, 51, 52, 53, 
	54, 57, 56, 55, 1, 1, 13, 12, 
	1, 46, 45, 1, 0
};

static const char _date_machine_trans_targs[] = {
	2, 0, 3, 100, 101, 44, 99, 4, 
	27, 5, 19, 26, 6, 18, 7, 102, 
	8, 9, 10, 11, 12, 13, 14, 15, 
	16, 17, 20, 21, 22, 24, 25, 23, 
	103, 28, 29, 30, 43, 31, 32, 33, 
	41, 42, 34, 35, 104, 36, 40, 37, 
	38, 39, 102, 45, 77, 79, 80, 46, 
	81, 53, 46, 76, 69, 49, 47, 48, 
	102, 50, 73, 74, 75, 51, 51, 52, 
	54, 67, 68, 60, 55, 60, 61, 64, 
	59, 56, 57, 58, 62, 63, 63, 65, 
	66, 66, 70, 72, 71, 71, 102, 78, 
	82, 96, 98, 88, 83, 88, 94, 95, 
	87, 84, 85, 86, 89, 90, 48, 48, 
	48, 91, 92, 93, 97
};

static const char _date_machine_trans_actions[] = {
	41, 0, 1, 0, 0, 0, 0, 9, 
	0, 0, 1, 1, 1, 1, 15, 3, 
	0, 1, 17, 0, 1, 19, 0, 35, 
	21, 21, 11, 0, 1, 1, 1, 13, 
	3, 0, 9, 1, 1, 0, 11, 1, 
	1, 1, 13, 0, 3, 1, 1, 15, 
	1, 17, 5, 1, 1, 1, 1, 1, 
	0, 0, 0, 27, 25, 23, 0, 27, 
	7, 1, 1, 1, 1, 1, 0, 27, 
	1, 1, 1, 1, 0, 0, 29, 31, 
	33, 0, 0, 0, 1, 1, 0, 1, 
	1, 0, 1, 1, 1, 0, 38, 0, 
	1, 1, 1, 1, 0, 0, 29, 31, 
	33, 0, 0, 0, 0, 0, 29, 31, 
	33, 0, 0, 0, 0
};

static const int date_machine_start = 1;
static const int date_machine_first_final = 102;
static const int date_machine_error = 0;

static const int date_machine_en_main = 1;


#line 40 "mtime_iso8601.rl"



struct internal_datetime
  {
    char            sign_of_year;
    int64_t         year;
    int             month;
    int             day;
    int             hour;
    int             minute;
    int             second;
    int 	    ms;
  };


static 
void 
date_machine( char *str, ISO8601_STATUS* stat, struct internal_datetime* dtObj, struct iso8601_duration* duObj)
  {
    char *p = str, *pe = str + strlen( str );
    char *ts, *te = 0;
    int cs;

    RAISE_YEAR_OUT_OF_BOUND_EXCEPTION = false;	
    RAISE_SECOND_UPPER_LIMIT_EXCEPTION = false;	

    
#line 319 "mtime_iso8601.c"
	{
	cs = date_machine_start;
	}

#line 324 "mtime_iso8601.c"
	{
	int _klen;
	unsigned int _trans;
	const char *_acts;
	unsigned int _nacts;
	const char *_keys;

	if ( p == pe )
		goto _test_eof;
	if ( cs == 0 )
		goto _out;
_resume:
	_keys = _date_machine_trans_keys + _date_machine_key_offsets[cs];
	_trans = _date_machine_index_offsets[cs];

	_klen = _date_machine_single_lengths[cs];
	if ( _klen > 0 ) {
		const char *_lower = _keys;
		const char *_mid;
		const char *_upper = _keys + _klen - 1;
		while (1) {
			if ( _upper < _lower )
				break;

			_mid = _lower + ((_upper-_lower) >> 1);
			if ( (*p) < *_mid )
				_upper = _mid - 1;
			else if ( (*p) > *_mid )
				_lower = _mid + 1;
			else {
				_trans += (unsigned int)(_mid - _keys);
				goto _match;
			}
		}
		_keys += _klen;
		_trans += _klen;
	}

	_klen = _date_machine_range_lengths[cs];
	if ( _klen > 0 ) {
		const char *_lower = _keys;
		const char *_mid;
		const char *_upper = _keys + (_klen<<1) - 2;
		while (1) {
			if ( _upper < _lower )
				break;

			_mid = _lower + (((_upper-_lower) >> 1) & ~1);
			if ( (*p) < _mid[0] )
				_upper = _mid - 2;
			else if ( (*p) > _mid[1] )
				_lower = _mid + 2;
			else {
				_trans += (unsigned int)((_mid - _keys)>>1);
				goto _match;
			}
		}
		_trans += _klen;
	}

_match:
	_trans = _date_machine_indicies[_trans];
	cs = _date_machine_trans_targs[_trans];

	if ( _date_machine_trans_actions[_trans] == 0 )
		goto _again;

	_acts = _date_machine_actions + _date_machine_trans_actions[_trans];
	_nacts = (unsigned int) *_acts++;
	while ( _nacts-- > 0 )
	{
		switch ( *_acts++ )
		{
	case 0:
#line 69 "mtime_iso8601.rl"
	{
	    ts = p;
	  }
	break;
	case 1:
#line 74 "mtime_iso8601.rl"
	{
	    *stat = DATETIME_MATCH;
	  }
	break;
	case 2:
#line 79 "mtime_iso8601.rl"
	{
	    *stat = DURATION_MATCH_STD;
	  }
	break;
	case 3:
#line 84 "mtime_iso8601.rl"
	{
            *stat = DURATION_MATCH_LONG;
          }
	break;
	case 4:
#line 89 "mtime_iso8601.rl"
	{
	    dtObj->sign_of_year = (*p);
	  }
	break;
	case 5:
#line 94 "mtime_iso8601.rl"
	{
	    duObj->sign = (*p);
	  }
	break;
	case 6:
#line 99 "mtime_iso8601.rl"
	{
	    te = p+1; 
	    /* Reset ts to point to begining of string. */
	    ts = str;                      

	    char _year[MAX_BUFFER_LENGTH] = {'\0'};
	    strncpy( _year, ts, (size_t)(te-ts));
	    _year[MAX_BUFFER_LENGTH-1] = '\0';
	    
	    /* To ensure strtol works. */
	    if ( _year[0] == '$')
	      _year[0] = '-';

	    char *end;
	    dtObj->year = strtol(_year,&end, 10);
	    
            //TODO on LUIS: Should we have similar range checks on duration long strings now that we support arbitrariry strigs like PT1000202S?
	    /* Year might be too large. */
	    if ((errno == ERANGE) || (dtObj->year > YEAR_UPPER_BOUND) || (dtObj->year < YEAR_LOWER_BOUND))
	      {
		RAISE_YEAR_OUT_OF_BOUND_EXCEPTION = true;
	      }
	  }
	break;
	case 7:
#line 124 "mtime_iso8601.rl"
	{
	    te = p+1;
	    char _month[MAX_BUFFER_LENGTH] = {'\0'};
	    strncpy( _month, ts, (size_t)(te-ts));
	    _month[MAX_BUFFER_LENGTH-1] = '\0';
	    dtObj->month = atoi(_month);
	  }
	break;
	case 8:
#line 133 "mtime_iso8601.rl"
	{
	    te = p+1;
	    char _day[MAX_BUFFER_LENGTH] = {'\0'};
	    strncpy( _day, ts, (size_t)(te-ts));
	    _day[MAX_BUFFER_LENGTH-1] = '\0';
	    dtObj->day = atoi(_day);
	  }
	break;
	case 9:
#line 142 "mtime_iso8601.rl"
	{
	    te = p+1;
	    char _hour[MAX_BUFFER_LENGTH] = {'\0'};
	    strncpy( _hour, ts, (size_t)(te-ts));
	    _hour[MAX_BUFFER_LENGTH-1] = '\0';
	    dtObj->hour = atoi(_hour);
	  }
	break;
	case 10:
#line 151 "mtime_iso8601.rl"
	{
	    te = p+1;
	    char _minute[MAX_BUFFER_LENGTH] = {'\0'};
	    strncpy( _minute, ts, (size_t)(te-ts));
	    _minute[MAX_BUFFER_LENGTH-1] = '\0';
	    dtObj->minute = atoi(_minute);
	  }
	break;
	case 11:
#line 160 "mtime_iso8601.rl"
	{
	    te = p+1;
	    char _second[MAX_BUFFER_LENGTH] = {'\0'};
	    strncpy( _second, ts, (size_t)(te-ts));
	    _second[MAX_BUFFER_LENGTH-1] = '\0';
	    dtObj->second = atoi(_second);                
	  }
	break;
	case 12:
#line 169 "mtime_iso8601.rl"
	{
	    te = p+1;
	    char _ms[8] = {'\0'};
	    strncpy( _ms, ts, (size_t)(te-ts));
	    _ms[8-1] = '\0';
	    dtObj->ms = atoi(_ms);
	  }
	break;
	case 13:
#line 179 "mtime_iso8601.rl"
	{
	    te = p;                 
	    char _du_year[MAX_BUFFER_LENGTH] = {'\0'};
	    strncpy( _du_year, ts, (size_t)(te-ts));
	    _du_year[MAX_BUFFER_LENGTH-1] = '\0';

	    char *end;
            duObj->year = strtol(_du_year,&end, 10);

            if ((errno == ERANGE) || ((duObj->sign == '$') && (duObj->year > (-1*YEAR_LOWER_BOUND))) || ((duObj->year > YEAR_UPPER_BOUND) && (duObj->sign != '$')))
                RAISE_YEAR_OUT_OF_BOUND_EXCEPTION = true;

	  }
	break;
	case 14:
#line 194 "mtime_iso8601.rl"
	{
	    te = p;
	    char _du_month[MAX_BUFFER_LENGTH] = {'\0'};
	    strncpy( _du_month, ts, (size_t)(te-ts));
	    _du_month[MAX_BUFFER_LENGTH-1] = '\0';
	    duObj->month = atoi(_du_month);
	  }
	break;
	case 15:
#line 203 "mtime_iso8601.rl"
	{
	    te = p;
	    char _du_day[MAX_BUFFER_LENGTH] = {'\0'};
	    strncpy( _du_day, ts, (size_t)(te-ts));
	    _du_day[MAX_BUFFER_LENGTH-1] = '\0';
	    duObj->day = atoi(_du_day);     
	  }
	break;
	case 16:
#line 212 "mtime_iso8601.rl"
	{
	    te = p;
	    char _du_hour[MAX_BUFFER_LENGTH] = {'\0'};
	    strncpy( _du_hour, ts, (size_t)(te-ts));
	    _du_hour[MAX_BUFFER_LENGTH-1] = '\0';
	    duObj->hour = atoi(_du_hour);
	  }
	break;
	case 17:
#line 221 "mtime_iso8601.rl"
	{
	    te = p;
	    char _du_minute[MAX_BUFFER_LENGTH] = {'\0'};
	    strncpy( _du_minute, ts, (size_t)(te-ts));
	    _du_minute[MAX_BUFFER_LENGTH-1] = '\0';
	    duObj->minute = atoi(_du_minute);
	  }
	break;
	case 18:
#line 230 "mtime_iso8601.rl"
	{
	    te = p;
	    char _du_second[MAX_BUFFER_LENGTH] = {'\0'};
	    char* _du_ms;
	    int _ms;

	    
	    strncpy( _du_second, ts, (size_t)(te-ts));
	    _du_second[MAX_BUFFER_LENGTH-1] = '\0';
            duObj->second = atoi(_du_second);

	    if(strstr(_du_second,"."))
	      {
		_du_ms = (strstr(_du_second,".")+1);
		if(_du_ms[0] == '-')
		  _du_ms = _du_ms + 1;

		_ms = atoi(_du_ms);

		if(strlen(_du_ms) == 1)
		  duObj->ms = _ms*100;
		else if(strlen(_du_ms) == 2)
		  duObj->ms = _ms*10;
		else
		  duObj->ms = _ms;        
	      }               
	  }
	break;
#line 606 "mtime_iso8601.c"
		}
	}

_again:
	if ( cs == 0 )
		goto _out;
	if ( ++p != pe )
		goto _resume;
	_test_eof: {}
	_out: {}
	}

#line 488 "mtime_iso8601.rl"

    
}

/* Internal function which calls the state machine. */
static 
ISO8601_STATUS 
get_date_time(const char* buffer, struct iso8601_datetime* datetimeObj, struct iso8601_duration* durationObj)
  {
    /* Create a local buffer and copy the string to be tested. */
    char buf[MAX_BUFFER_LENGTH] = {'\0'};
    strncpy(buf,buffer,MAX_BUFFER_LENGTH);
    buf[MAX_BUFFER_LENGTH-1] = '\0';

    /* Initialize Success or Failure flag. */
    ISO8601_STATUS stat = FAILURE;

    /* Placeholder for values of DateTime and Duration. */
    struct internal_datetime dtObj = {0};
    struct iso8601_duration duObj = {0};

    /* Initialize month and day to 1. In case these values are not specified in the buffer
       the default value should be 1. For eg. Date 1999-12 should return Year 1999, Month
       12 and DATE as "1".
    */
    dtObj.month = 1;
    dtObj.day = 1;

    /* Ragel expects \n at the end of the string. */
    char* replace = strchr(buf, '\0');
    *replace = '\n';

    /*The fact that '-' sign is used to denote negative years as well as a seperator in datetime 
      causes the regex to fail in certain scenarios. The fix ( hack? ) is to replace the - sign 
      with a '$' sign and copy back the value after processing. 
    */
    if(buf[0] == '-')
      buf[0] = '$';


    /* Execute Ragel Machine. */
    date_machine(buf,&stat,&dtObj,&duObj);

    /* stat contains the type of match. */
    if((stat == DATETIME_MATCH) && (RAISE_YEAR_OUT_OF_BOUND_EXCEPTION == false))
      {       
	/* Set sign of year. */
	if(dtObj.sign_of_year == '$')
	  datetimeObj->sign_of_year = '-';
	else
	  datetimeObj->sign_of_year = '+';

	/* Set data. */
	datetimeObj->year 	= dtObj.year;
	datetimeObj->month  	= dtObj.month;
	datetimeObj->day 	= dtObj.day;               
	datetimeObj->hour 	= dtObj.hour;
	datetimeObj->minute 	= dtObj.minute;
	datetimeObj->second 	= dtObj.second;
	datetimeObj->ms 	= dtObj.ms;
      }               
    else if((stat == DURATION_MATCH_STD || stat == DURATION_MATCH_LONG) && (RAISE_YEAR_OUT_OF_BOUND_EXCEPTION == false))
      {
       if (stat == DURATION_MATCH_STD)    /* STD: eg. P01Y05M */
         durationObj->flag_std_form = true;
       else				  /*LONG: eg. P17M    */
         durationObj->flag_std_form = false;
  
	/* Set sign of duration. */
	if (duObj.sign == '$')
	  durationObj->sign = '-';
	else
	  durationObj->sign = '+';

	/* Set rest. */
	durationObj->year   = duObj.year;
	durationObj->month  = duObj.month;
	durationObj->day    = duObj.day;
	durationObj->hour   = duObj.hour;
	durationObj->minute = duObj.minute;
	durationObj->second = duObj.second;
	durationObj->ms     = duObj.ms;
      }
    else
      {
        stat = FAILURE;
      }

    return stat;
  }


/*Check DateTime string compliance and get DateTime values. */
ISO8601_STATUS 
verify_string_datetime(const char* test_string,struct iso8601_datetime* dummy_isoDtObj)
  {
    ISO8601_STATUS stat = FAILURE;
    struct iso8601_duration* dummy_isoDObj = new_iso8601_duration('+',0,0,0,0,0,0,0);
    if (dummy_isoDObj == NULL)
      return FAILURE;

    stat = get_date_time(test_string, dummy_isoDtObj, dummy_isoDObj);

    deallocate_iso8601_duration(dummy_isoDObj);

    return stat;
  }

/*Check TimeDelta string compliance and get duration values.*/
ISO8601_STATUS
verify_string_duration(const char* test_string, struct iso8601_duration* dummy_isoDObj)
  {
    ISO8601_STATUS stat = FAILURE;
    struct iso8601_datetime* dummy_isoDtObj = new_iso8601_datetime('+',0,0,0,0,0,0,0);
    if ( dummy_isoDtObj == NULL)
      return FAILURE;

    stat = get_date_time(test_string, dummy_isoDtObj, dummy_isoDObj);

    deallocate_iso8601_datetime(dummy_isoDtObj);

    return stat;
  }


struct iso8601_datetime* 
new_iso8601_datetime( char _sign_of_year, int64_t _year, int _month, int _day, int _hour, int _minute, int _second, int _ms)
  {
    struct iso8601_datetime* isoDtObj = (struct iso8601_datetime*)calloc(1,sizeof(struct iso8601_datetime));
    if (isoDtObj == NULL)
      return NULL;

    isoDtObj->sign_of_year 	= _sign_of_year;
    isoDtObj->year 		= _year;
    isoDtObj->month 		= _month;
    isoDtObj->day 		= _day;
    isoDtObj->hour 		= _hour;
    isoDtObj->minute 		= _minute;
    isoDtObj->second 		= _second;
    isoDtObj->ms 		= _ms;

    return isoDtObj;
  }


void 
deallocate_iso8601_datetime(struct iso8601_datetime* iso8601_datetimeObj)
  {
    if ( iso8601_datetimeObj != NULL)
      {
	free(iso8601_datetimeObj);
	iso8601_datetimeObj = NULL;
      }
  }

struct iso8601_duration* 
new_iso8601_duration( char _sign, int64_t _year, int _month, int _day, int _hour, int _minute, int _second, int _ms )
  {
    struct iso8601_duration* isoDObj = (struct iso8601_duration*)calloc(1,sizeof(struct iso8601_duration));
    if (isoDObj == NULL)
      return NULL;

    isoDObj->sign 	= _sign;
    isoDObj->year 	= _year;
    isoDObj->month 	= _month;
    isoDObj->day 	= _day;
    isoDObj->hour 	= _hour;
    isoDObj->minute 	= _minute;
    isoDObj->second 	= _second;
    isoDObj->ms 	= _ms;

    return isoDObj;
  }

void 
deallocate_iso8601_duration(struct iso8601_duration* iso8601_durationObj)
  {
    if ( iso8601_durationObj != NULL )
      {
	free(iso8601_durationObj);
	iso8601_durationObj = NULL;
      }
  }

/*! \endcond */
