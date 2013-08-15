
#line 1 "iso8601.rl"
/*! \cond PRIVATE */
/**
  * @brief ISO 8601_2004 complaint Time.
  *
  * @author Luis Kornblueh, Rahul Sinha. MPIM.
  * @date March 2013
  *
  * @note USAGE: Compile this rl file and generate iso8601.c file. Compile the iso8601.c file using gcc. iso8601.h file needs to be edited seperately. match_found = 1 => DATE/DATETIME. match_found = 2 => Duration. Else malformed string and hence REJECT.
  */

//file iso8601.rl

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdint.h>

#include "iso8601.h"

#define MAX_BUFFER_LENGTH 32


#line 26 "iso8601.c"
static const char _date_machine_actions[] = {
	0, 1, 0, 1, 1, 1, 2, 1, 
	5, 1, 6, 1, 7, 1, 8, 1, 
	9, 1, 10, 1, 11, 1, 12, 1, 
	13, 1, 14, 1, 15, 1, 16, 1, 
	17, 1, 18, 1, 19, 2, 0, 5, 
	2, 0, 8, 2, 0, 9, 2, 0, 
	10, 2, 0, 11, 2, 0, 12, 2, 
	6, 9, 2, 7, 10, 2, 8, 0, 
	2, 9, 0, 2, 9, 11, 2, 10, 
	0, 2, 10, 11, 2, 11, 0, 2, 
	11, 9, 2, 11, 10, 3, 0, 9, 
	10, 3, 0, 10, 11, 3, 0, 11, 
	9, 3, 0, 11, 10, 3, 3, 0, 
	4, 3, 7, 0, 10, 3, 7, 9, 
	10, 3, 7, 10, 9, 3, 9, 0, 
	11, 3, 9, 10, 11, 3, 9, 11, 
	10, 3, 10, 0, 11, 3, 10, 11, 
	0, 3, 10, 11, 9, 4, 0, 10, 
	11, 9, 4, 7, 0, 9, 10, 4, 
	9, 0, 10, 11
};

static const int date_machine_start = 1;
static const int date_machine_first_final = 240;
static const int date_machine_error = 0;

static const int date_machine_en_main = 1;


#line 25 "iso8601.rl"


struct internal_datetime
  {
    char            sign_of_year;
    int64_t         year;
    int             month;
    int             day;
    char            flag_365type_day;
    int             hour;
    int             minute;
    int             second;
    int64_t         ms;
    char	    timeZoneOffSet;
  };

static 
void 
date_machine( char *str, ISO8601_STATUS* stat, struct internal_datetime* dtObj, struct iso8601_duration* duObj)
  {
    char *p = str, *pe = str + strlen( str );
    char *ts, *te = 0;
    int cs;

    
#line 83 "iso8601.c"
	{
	cs = date_machine_start;
	}

#line 88 "iso8601.c"
	{
	const char *_acts;
	unsigned int _nacts;

	if ( p == pe )
		goto _test_eof;
	if ( cs == 0 )
		goto _out;
_resume:
	switch ( cs ) {
case 1:
	switch( (*p) ) {
		case 10: goto tr0;
		case 36: goto tr2;
		case 43: goto tr2;
		case 45: goto tr3;
		case 80: goto tr5;
		case 84: goto tr6;
	}
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr4;
	goto tr1;
case 0:
	goto _out;
case 240:
	goto tr1;
case 2:
	switch( (*p) ) {
		case 45: goto tr7;
		case 80: goto tr8;
	}
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr4;
	goto tr1;
case 3:
	switch( (*p) ) {
		case 10: goto tr10;
		case 32: goto tr9;
		case 48: goto tr11;
		case 49: goto tr12;
		case 50: goto tr13;
		case 51: goto tr14;
		case 84: goto tr9;
	}
	if ( 9 <= (*p) && (*p) <= 13 )
		goto tr9;
	goto tr1;
case 4:
	if ( (*p) == 50 )
		goto tr16;
	if ( 48 <= (*p) && (*p) <= 49 )
		goto tr15;
	goto tr1;
case 5:
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr17;
	goto tr1;
case 6:
	switch( (*p) ) {
		case 10: goto tr18;
		case 58: goto tr19;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	goto tr1;
case 7:
	if ( 48 <= (*p) && (*p) <= 53 )
		goto tr21;
	goto tr1;
case 8:
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr22;
	goto tr1;
case 9:
	switch( (*p) ) {
		case 10: goto tr18;
		case 58: goto tr23;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	goto tr1;
case 10:
	if ( 48 <= (*p) && (*p) <= 53 )
		goto tr24;
	goto tr1;
case 11:
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr25;
	goto tr1;
case 12:
	switch( (*p) ) {
		case 10: goto tr18;
		case 44: goto tr26;
		case 46: goto tr26;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	goto tr1;
case 13:
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr27;
	goto tr1;
case 14:
	switch( (*p) ) {
		case 10: goto tr18;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr28;
	goto tr1;
case 15:
	switch( (*p) ) {
		case 10: goto tr18;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr29;
	goto tr1;
case 16:
	switch( (*p) ) {
		case 10: goto tr18;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	goto tr1;
case 17:
	if ( (*p) == 10 )
		goto tr18;
	goto tr1;
case 18:
	if ( (*p) == 52 )
		goto tr30;
	if ( 48 <= (*p) && (*p) <= 51 )
		goto tr17;
	goto tr1;
case 19:
	switch( (*p) ) {
		case 10: goto tr18;
		case 58: goto tr31;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	goto tr1;
case 20:
	if ( (*p) == 48 )
		goto tr32;
	goto tr1;
case 21:
	if ( (*p) == 48 )
		goto tr33;
	goto tr1;
case 22:
	switch( (*p) ) {
		case 10: goto tr18;
		case 58: goto tr34;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	goto tr1;
case 23:
	if ( (*p) == 48 )
		goto tr35;
	goto tr1;
case 24:
	if ( (*p) == 48 )
		goto tr36;
	goto tr1;
case 25:
	switch( (*p) ) {
		case 10: goto tr18;
		case 44: goto tr37;
		case 46: goto tr37;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	goto tr1;
case 26:
	if ( (*p) == 48 )
		goto tr38;
	goto tr1;
case 27:
	switch( (*p) ) {
		case 10: goto tr18;
		case 48: goto tr39;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	goto tr1;
case 28:
	switch( (*p) ) {
		case 10: goto tr18;
		case 48: goto tr29;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	goto tr1;
case 241:
	if ( (*p) == 50 )
		goto tr16;
	if ( 48 <= (*p) && (*p) <= 49 )
		goto tr15;
	goto tr1;
case 29:
	if ( (*p) == 48 )
		goto tr40;
	if ( 49 <= (*p) && (*p) <= 57 )
		goto tr41;
	goto tr1;
case 30:
	switch( (*p) ) {
		case 10: goto tr18;
		case 58: goto tr19;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( 49 <= (*p) && (*p) <= 57 )
		goto tr42;
	goto tr1;
case 31:
	switch( (*p) ) {
		case 10: goto tr10;
		case 32: goto tr9;
		case 50: goto tr16;
		case 84: goto tr9;
	}
	if ( (*p) > 13 ) {
		if ( 48 <= (*p) && (*p) <= 49 )
			goto tr15;
	} else if ( (*p) >= 9 )
		goto tr9;
	goto tr1;
case 32:
	switch( (*p) ) {
		case 10: goto tr10;
		case 32: goto tr9;
		case 45: goto tr43;
		case 50: goto tr45;
		case 58: goto tr19;
		case 84: goto tr9;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) < 48 ) {
		if ( 9 <= (*p) && (*p) <= 13 )
			goto tr9;
	} else if ( (*p) > 49 ) {
		if ( 51 <= (*p) && (*p) <= 57 )
			goto tr42;
	} else
		goto tr44;
	goto tr1;
case 33:
	switch( (*p) ) {
		case 48: goto tr46;
		case 51: goto tr48;
	}
	if ( 49 <= (*p) && (*p) <= 50 )
		goto tr47;
	goto tr1;
case 34:
	if ( 49 <= (*p) && (*p) <= 57 )
		goto tr49;
	goto tr1;
case 35:
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr49;
	goto tr1;
case 36:
	if ( 48 <= (*p) && (*p) <= 49 )
		goto tr49;
	goto tr1;
case 37:
	switch( (*p) ) {
		case 10: goto tr10;
		case 32: goto tr9;
		case 50: goto tr51;
		case 84: goto tr9;
	}
	if ( (*p) < 48 ) {
		if ( 9 <= (*p) && (*p) <= 13 )
			goto tr9;
	} else if ( (*p) > 49 ) {
		if ( 51 <= (*p) && (*p) <= 57 )
			goto tr17;
	} else
		goto tr50;
	goto tr1;
case 38:
	switch( (*p) ) {
		case 10: goto tr18;
		case 58: goto tr19;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr17;
	goto tr1;
case 39:
	switch( (*p) ) {
		case 10: goto tr18;
		case 52: goto tr30;
		case 58: goto tr19;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( 48 <= (*p) && (*p) <= 51 )
		goto tr17;
	goto tr1;
case 40:
	switch( (*p) ) {
		case 10: goto tr10;
		case 32: goto tr9;
		case 50: goto tr51;
		case 51: goto tr17;
		case 52: goto tr30;
		case 84: goto tr9;
	}
	if ( (*p) > 13 ) {
		if ( 48 <= (*p) && (*p) <= 49 )
			goto tr50;
	} else if ( (*p) >= 9 )
		goto tr9;
	goto tr1;
case 41:
	if ( (*p) > 50 ) {
		if ( 51 <= (*p) && (*p) <= 57 )
			goto tr52;
	} else if ( (*p) >= 48 )
		goto tr41;
	goto tr1;
case 42:
	switch( (*p) ) {
		case 10: goto tr18;
		case 58: goto tr19;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr42;
	goto tr1;
case 43:
	if ( (*p) == 52 )
		goto tr53;
	if ( (*p) > 51 ) {
		if ( 53 <= (*p) && (*p) <= 57 )
			goto tr54;
	} else if ( (*p) >= 48 )
		goto tr52;
	goto tr1;
case 44:
	switch( (*p) ) {
		case 10: goto tr18;
		case 58: goto tr31;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr42;
	goto tr1;
case 45:
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr42;
	goto tr1;
case 46:
	if ( (*p) == 54 )
		goto tr55;
	if ( 48 <= (*p) && (*p) <= 53 )
		goto tr54;
	goto tr1;
case 47:
	if ( 48 <= (*p) && (*p) <= 54 )
		goto tr42;
	goto tr1;
case 48:
	if ( (*p) == 45 )
		goto tr56;
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr57;
	goto tr1;
case 49:
	if ( (*p) == 45 )
		goto tr56;
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr58;
	goto tr1;
case 50:
	if ( (*p) == 45 )
		goto tr56;
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr59;
	goto tr1;
case 51:
	switch( (*p) ) {
		case 45: goto tr60;
		case 48: goto tr61;
		case 49: goto tr62;
		case 50: goto tr63;
		case 51: goto tr64;
	}
	if ( 52 <= (*p) && (*p) <= 57 )
		goto tr65;
	goto tr1;
case 52:
	switch( (*p) ) {
		case 48: goto tr66;
		case 49: goto tr67;
		case 50: goto tr68;
		case 51: goto tr14;
	}
	goto tr1;
case 53:
	if ( (*p) == 48 )
		goto tr69;
	if ( 49 <= (*p) && (*p) <= 57 )
		goto tr70;
	goto tr1;
case 54:
	if ( 49 <= (*p) && (*p) <= 57 )
		goto tr42;
	goto tr1;
case 55:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr43;
		case 50: goto tr45;
	}
	if ( (*p) > 49 ) {
		if ( 51 <= (*p) && (*p) <= 57 )
			goto tr42;
	} else if ( (*p) >= 48 )
		goto tr44;
	goto tr1;
case 56:
	if ( (*p) > 50 ) {
		if ( 51 <= (*p) && (*p) <= 57 )
			goto tr54;
	} else if ( (*p) >= 48 )
		goto tr70;
	goto tr1;
case 57:
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr54;
	goto tr1;
case 58:
	switch( (*p) ) {
		case 45: goto tr56;
		case 48: goto tr71;
	}
	if ( 49 <= (*p) && (*p) <= 57 )
		goto tr72;
	goto tr1;
case 59:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 48: goto tr73;
		case 58: goto tr19;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) > 53 ) {
		if ( 54 <= (*p) && (*p) <= 57 )
			goto tr75;
	} else if ( (*p) >= 49 )
		goto tr74;
	goto tr1;
case 60:
	if ( (*p) == 45 )
		goto tr56;
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr76;
	goto tr1;
case 61:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) > 53 ) {
		if ( 54 <= (*p) && (*p) <= 57 )
			goto tr65;
	} else if ( (*p) >= 48 )
		goto tr77;
	goto tr1;
case 62:
	if ( (*p) == 45 )
		goto tr56;
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr78;
	goto tr1;
case 63:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) > 46 ) {
		if ( 48 <= (*p) && (*p) <= 57 )
			goto tr65;
	} else if ( (*p) >= 44 )
		goto tr26;
	goto tr1;
case 64:
	if ( (*p) == 45 )
		goto tr56;
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr65;
	goto tr1;
case 65:
	switch( (*p) ) {
		case 10: goto tr80;
		case 32: goto tr79;
		case 45: goto tr56;
		case 50: goto tr82;
		case 84: goto tr79;
	}
	if ( (*p) < 48 ) {
		if ( 9 <= (*p) && (*p) <= 13 )
			goto tr79;
	} else if ( (*p) > 49 ) {
		if ( 51 <= (*p) && (*p) <= 57 )
			goto tr76;
	} else
		goto tr81;
	goto tr1;
case 66:
	if ( (*p) == 50 )
		goto tr84;
	if ( 48 <= (*p) && (*p) <= 49 )
		goto tr83;
	goto tr1;
case 67:
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr85;
	goto tr1;
case 68:
	switch( (*p) ) {
		case 10: goto tr18;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( 48 <= (*p) && (*p) <= 53 )
		goto tr86;
	goto tr1;
case 69:
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr87;
	goto tr1;
case 70:
	switch( (*p) ) {
		case 10: goto tr18;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( 48 <= (*p) && (*p) <= 53 )
		goto tr24;
	goto tr1;
case 71:
	if ( (*p) == 52 )
		goto tr88;
	if ( 48 <= (*p) && (*p) <= 51 )
		goto tr85;
	goto tr1;
case 72:
	switch( (*p) ) {
		case 10: goto tr18;
		case 48: goto tr89;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	goto tr1;
case 73:
	if ( (*p) == 48 )
		goto tr90;
	goto tr1;
case 74:
	switch( (*p) ) {
		case 10: goto tr18;
		case 48: goto tr35;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	goto tr1;
case 242:
	if ( (*p) == 50 )
		goto tr84;
	if ( 48 <= (*p) && (*p) <= 49 )
		goto tr83;
	goto tr1;
case 75:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) > 53 ) {
		if ( 54 <= (*p) && (*p) <= 57 )
			goto tr92;
	} else if ( (*p) >= 48 )
		goto tr91;
	goto tr1;
case 76:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) > 53 ) {
		if ( 54 <= (*p) && (*p) <= 57 )
			goto tr78;
	} else if ( (*p) >= 48 )
		goto tr93;
	goto tr1;
case 77:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) > 46 ) {
		if ( 48 <= (*p) && (*p) <= 57 )
			goto tr76;
	} else if ( (*p) >= 44 )
		goto tr26;
	goto tr1;
case 78:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) > 53 ) {
		if ( 54 <= (*p) && (*p) <= 57 )
			goto tr65;
	} else if ( (*p) >= 48 )
		goto tr73;
	goto tr1;
case 79:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 52: goto tr94;
		case 53: goto tr77;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) > 51 ) {
		if ( 54 <= (*p) && (*p) <= 57 )
			goto tr65;
	} else if ( (*p) >= 48 )
		goto tr91;
	goto tr1;
case 80:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 48: goto tr95;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( 49 <= (*p) && (*p) <= 57 )
		goto tr78;
	goto tr1;
case 81:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 48: goto tr96;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) > 46 ) {
		if ( 49 <= (*p) && (*p) <= 57 )
			goto tr65;
	} else if ( (*p) >= 44 )
		goto tr26;
	goto tr1;
case 82:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 48: goto tr97;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( 49 <= (*p) && (*p) <= 57 )
		goto tr65;
	goto tr1;
case 83:
	switch( (*p) ) {
		case 45: goto tr56;
		case 48: goto tr98;
	}
	if ( 49 <= (*p) && (*p) <= 57 )
		goto tr65;
	goto tr1;
case 84:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) > 46 ) {
		if ( 48 <= (*p) && (*p) <= 57 )
			goto tr65;
	} else if ( (*p) >= 44 )
		goto tr37;
	goto tr1;
case 85:
	switch( (*p) ) {
		case 10: goto tr80;
		case 32: goto tr79;
		case 45: goto tr56;
		case 50: goto tr100;
		case 84: goto tr79;
	}
	if ( (*p) < 48 ) {
		if ( 9 <= (*p) && (*p) <= 13 )
			goto tr79;
	} else if ( (*p) > 49 ) {
		if ( 51 <= (*p) && (*p) <= 57 )
			goto tr65;
	} else
		goto tr99;
	goto tr1;
case 86:
	if ( (*p) == 45 )
		goto tr56;
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr92;
	goto tr1;
case 87:
	switch( (*p) ) {
		case 45: goto tr56;
		case 52: goto tr101;
	}
	if ( (*p) > 51 ) {
		if ( 53 <= (*p) && (*p) <= 57 )
			goto tr65;
	} else if ( (*p) >= 48 )
		goto tr92;
	goto tr1;
case 88:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 48: goto tr102;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( 49 <= (*p) && (*p) <= 57 )
		goto tr65;
	goto tr1;
case 89:
	switch( (*p) ) {
		case 45: goto tr56;
		case 48: goto tr96;
	}
	if ( 49 <= (*p) && (*p) <= 57 )
		goto tr65;
	goto tr1;
case 90:
	switch( (*p) ) {
		case 45: goto tr56;
		case 48: goto tr103;
		case 49: goto tr104;
		case 50: goto tr105;
		case 51: goto tr106;
		case 58: goto tr19;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) > 53 ) {
		if ( 54 <= (*p) && (*p) <= 57 )
			goto tr75;
	} else if ( (*p) >= 52 )
		goto tr74;
	goto tr1;
case 91:
	switch( (*p) ) {
		case 10: goto tr80;
		case 32: goto tr79;
		case 45: goto tr56;
		case 48: goto tr107;
		case 49: goto tr108;
		case 50: goto tr109;
		case 84: goto tr79;
	}
	if ( (*p) > 13 ) {
		if ( 51 <= (*p) && (*p) <= 57 )
			goto tr110;
	} else if ( (*p) >= 9 )
		goto tr79;
	goto tr1;
case 92:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) > 53 ) {
		if ( 54 <= (*p) && (*p) <= 57 )
			goto tr92;
	} else if ( (*p) >= 48 )
		goto tr111;
	goto tr1;
case 93:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) > 53 ) {
		if ( 54 <= (*p) && (*p) <= 57 )
			goto tr113;
	} else if ( (*p) >= 48 )
		goto tr112;
	goto tr1;
case 94:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) < 48 ) {
		if ( 44 <= (*p) && (*p) <= 46 )
			goto tr26;
	} else if ( (*p) > 53 ) {
		if ( 54 <= (*p) && (*p) <= 57 )
			goto tr76;
	} else
		goto tr114;
	goto tr1;
case 95:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) > 53 ) {
		if ( 54 <= (*p) && (*p) <= 57 )
			goto tr78;
	} else if ( (*p) >= 48 )
		goto tr115;
	goto tr1;
case 96:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) > 46 ) {
		if ( 48 <= (*p) && (*p) <= 57 )
			goto tr78;
	} else if ( (*p) >= 44 )
		goto tr26;
	goto tr1;
case 97:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) < 48 ) {
		if ( 44 <= (*p) && (*p) <= 46 )
			goto tr26;
	} else if ( (*p) > 53 ) {
		if ( 54 <= (*p) && (*p) <= 57 )
			goto tr65;
	} else
		goto tr77;
	goto tr1;
case 98:
	switch( (*p) ) {
		case 10: goto tr80;
		case 32: goto tr79;
		case 45: goto tr56;
		case 50: goto tr117;
		case 84: goto tr79;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) < 48 ) {
		if ( 9 <= (*p) && (*p) <= 13 )
			goto tr79;
	} else if ( (*p) > 49 ) {
		if ( (*p) > 53 ) {
			if ( 54 <= (*p) && (*p) <= 57 )
				goto tr92;
		} else if ( (*p) >= 51 )
			goto tr111;
	} else
		goto tr116;
	goto tr1;
case 99:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) > 53 ) {
		if ( 54 <= (*p) && (*p) <= 57 )
			goto tr119;
	} else if ( (*p) >= 48 )
		goto tr118;
	goto tr1;
case 100:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) < 48 ) {
		if ( 44 <= (*p) && (*p) <= 46 )
			goto tr26;
	} else if ( (*p) > 53 ) {
		if ( 54 <= (*p) && (*p) <= 57 )
			goto tr76;
	} else
		goto tr120;
	goto tr1;
case 101:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) > 53 ) {
		if ( 54 <= (*p) && (*p) <= 57 )
			goto tr113;
	} else if ( (*p) >= 48 )
		goto tr121;
	goto tr1;
case 102:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) < 48 ) {
		if ( 44 <= (*p) && (*p) <= 46 )
			goto tr26;
	} else if ( (*p) > 53 ) {
		if ( 54 <= (*p) && (*p) <= 57 )
			goto tr78;
	} else
		goto tr115;
	goto tr1;
case 103:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) < 48 ) {
		if ( 44 <= (*p) && (*p) <= 46 )
			goto tr26;
	} else if ( (*p) > 53 ) {
		if ( 54 <= (*p) && (*p) <= 57 )
			goto tr65;
	} else
		goto tr122;
	goto tr1;
case 104:
	if ( (*p) == 45 )
		goto tr56;
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr113;
	goto tr1;
case 105:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 52: goto tr123;
		case 53: goto tr112;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) > 51 ) {
		if ( 54 <= (*p) && (*p) <= 57 )
			goto tr113;
	} else if ( (*p) >= 48 )
		goto tr118;
	goto tr1;
case 106:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 48: goto tr124;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) < 49 ) {
		if ( 44 <= (*p) && (*p) <= 46 )
			goto tr26;
	} else if ( (*p) > 53 ) {
		if ( 54 <= (*p) && (*p) <= 57 )
			goto tr76;
	} else
		goto tr114;
	goto tr1;
case 107:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 48: goto tr125;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) > 53 ) {
		if ( 54 <= (*p) && (*p) <= 57 )
			goto tr78;
	} else if ( (*p) >= 49 )
		goto tr115;
	goto tr1;
case 108:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 48: goto tr126;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) > 46 ) {
		if ( 49 <= (*p) && (*p) <= 57 )
			goto tr78;
	} else if ( (*p) >= 44 )
		goto tr26;
	goto tr1;
case 109:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 48: goto tr98;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) > 46 ) {
		if ( 49 <= (*p) && (*p) <= 57 )
			goto tr65;
	} else if ( (*p) >= 44 )
		goto tr26;
	goto tr1;
case 110:
	switch( (*p) ) {
		case 10: goto tr80;
		case 32: goto tr79;
		case 45: goto tr56;
		case 50: goto tr117;
		case 51: goto tr111;
		case 52: goto tr127;
		case 53: goto tr122;
		case 84: goto tr79;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) < 48 ) {
		if ( 9 <= (*p) && (*p) <= 13 )
			goto tr79;
	} else if ( (*p) > 49 ) {
		if ( 54 <= (*p) && (*p) <= 57 )
			goto tr65;
	} else
		goto tr116;
	goto tr1;
case 111:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 48: goto tr128;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( 49 <= (*p) && (*p) <= 57 )
		goto tr113;
	goto tr1;
case 112:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 48: goto tr129;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) < 49 ) {
		if ( 44 <= (*p) && (*p) <= 46 )
			goto tr26;
	} else if ( (*p) > 53 ) {
		if ( 54 <= (*p) && (*p) <= 57 )
			goto tr65;
	} else
		goto tr77;
	goto tr1;
case 113:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 48: goto tr126;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( 49 <= (*p) && (*p) <= 57 )
		goto tr78;
	goto tr1;
case 114:
	switch( (*p) ) {
		case 10: goto tr80;
		case 32: goto tr79;
		case 45: goto tr56;
		case 50: goto tr131;
		case 84: goto tr79;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) < 48 ) {
		if ( 9 <= (*p) && (*p) <= 13 )
			goto tr79;
	} else if ( (*p) > 49 ) {
		if ( (*p) > 53 ) {
			if ( 54 <= (*p) && (*p) <= 57 )
				goto tr65;
		} else if ( (*p) >= 51 )
			goto tr122;
	} else
		goto tr130;
	goto tr1;
case 115:
	if ( (*p) == 45 )
		goto tr56;
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr119;
	goto tr1;
case 116:
	switch( (*p) ) {
		case 45: goto tr56;
		case 52: goto tr132;
	}
	if ( (*p) > 51 ) {
		if ( 53 <= (*p) && (*p) <= 57 )
			goto tr113;
	} else if ( (*p) >= 48 )
		goto tr119;
	goto tr1;
case 117:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 48: goto tr133;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) < 49 ) {
		if ( 44 <= (*p) && (*p) <= 46 )
			goto tr26;
	} else if ( (*p) > 53 ) {
		if ( 54 <= (*p) && (*p) <= 57 )
			goto tr65;
	} else
		goto tr77;
	goto tr1;
case 118:
	switch( (*p) ) {
		case 45: goto tr56;
		case 48: goto tr134;
	}
	if ( 49 <= (*p) && (*p) <= 57 )
		goto tr78;
	goto tr1;
case 119:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 48: goto tr97;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) > 46 ) {
		if ( 49 <= (*p) && (*p) <= 57 )
			goto tr65;
	} else if ( (*p) >= 44 )
		goto tr26;
	goto tr1;
case 120:
	switch( (*p) ) {
		case 10: goto tr80;
		case 32: goto tr79;
		case 45: goto tr56;
		case 50: goto tr109;
		case 84: goto tr79;
	}
	if ( (*p) < 48 ) {
		if ( 9 <= (*p) && (*p) <= 13 )
			goto tr79;
	} else if ( (*p) > 49 ) {
		if ( 51 <= (*p) && (*p) <= 57 )
			goto tr110;
	} else
		goto tr108;
	goto tr1;
case 121:
	switch( (*p) ) {
		case 10: goto tr80;
		case 32: goto tr79;
		case 45: goto tr56;
		case 50: goto tr109;
		case 51: goto tr110;
		case 52: goto tr135;
		case 84: goto tr79;
	}
	if ( (*p) < 48 ) {
		if ( 9 <= (*p) && (*p) <= 13 )
			goto tr79;
	} else if ( (*p) > 49 ) {
		if ( 53 <= (*p) && (*p) <= 57 )
			goto tr136;
	} else
		goto tr108;
	goto tr1;
case 122:
	switch( (*p) ) {
		case 10: goto tr80;
		case 32: goto tr79;
		case 45: goto tr56;
		case 48: goto tr137;
		case 49: goto tr138;
		case 50: goto tr139;
		case 84: goto tr79;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) < 51 ) {
		if ( 9 <= (*p) && (*p) <= 13 )
			goto tr79;
	} else if ( (*p) > 53 ) {
		if ( 54 <= (*p) && (*p) <= 57 )
			goto tr65;
	} else
		goto tr77;
	goto tr1;
case 123:
	switch( (*p) ) {
		case 45: goto tr56;
		case 48: goto tr140;
	}
	if ( 49 <= (*p) && (*p) <= 57 )
		goto tr141;
	goto tr1;
case 124:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 48: goto tr142;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) < 49 ) {
		if ( 44 <= (*p) && (*p) <= 46 )
			goto tr26;
	} else if ( (*p) > 53 ) {
		if ( 54 <= (*p) && (*p) <= 57 )
			goto tr65;
	} else
		goto tr73;
	goto tr1;
case 125:
	switch( (*p) ) {
		case 45: goto tr56;
		case 48: goto tr143;
	}
	if ( 49 <= (*p) && (*p) <= 57 )
		goto tr76;
	goto tr1;
case 126:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) < 48 ) {
		if ( 44 <= (*p) && (*p) <= 46 )
			goto tr37;
	} else if ( (*p) > 53 ) {
		if ( 54 <= (*p) && (*p) <= 57 )
			goto tr65;
	} else
		goto tr77;
	goto tr1;
case 127:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) < 48 ) {
		if ( 44 <= (*p) && (*p) <= 46 )
			goto tr26;
	} else if ( (*p) > 53 ) {
		if ( 54 <= (*p) && (*p) <= 57 )
			goto tr65;
	} else
		goto tr73;
	goto tr1;
case 128:
	if ( (*p) == 45 )
		goto tr56;
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr141;
	goto tr1;
case 129:
	switch( (*p) ) {
		case 45: goto tr56;
		case 52: goto tr144;
	}
	if ( (*p) > 51 ) {
		if ( 53 <= (*p) && (*p) <= 57 )
			goto tr78;
	} else if ( (*p) >= 48 )
		goto tr141;
	goto tr1;
case 130:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 48: goto tr102;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) > 46 ) {
		if ( 49 <= (*p) && (*p) <= 57 )
			goto tr65;
	} else if ( (*p) >= 44 )
		goto tr26;
	goto tr1;
case 131:
	switch( (*p) ) {
		case 10: goto tr80;
		case 32: goto tr79;
		case 45: goto tr56;
		case 50: goto tr139;
		case 84: goto tr79;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) < 48 ) {
		if ( 9 <= (*p) && (*p) <= 13 )
			goto tr79;
	} else if ( (*p) > 49 ) {
		if ( (*p) > 53 ) {
			if ( 54 <= (*p) && (*p) <= 57 )
				goto tr65;
		} else if ( (*p) >= 51 )
			goto tr77;
	} else
		goto tr138;
	goto tr1;
case 132:
	switch( (*p) ) {
		case 10: goto tr80;
		case 32: goto tr79;
		case 45: goto tr56;
		case 50: goto tr82;
		case 84: goto tr79;
	}
	if ( (*p) < 48 ) {
		if ( 9 <= (*p) && (*p) <= 13 )
			goto tr79;
	} else if ( (*p) > 49 ) {
		if ( 51 <= (*p) && (*p) <= 57 )
			goto tr76;
	} else
		goto tr145;
	goto tr1;
case 133:
	switch( (*p) ) {
		case 10: goto tr80;
		case 32: goto tr79;
		case 45: goto tr56;
		case 50: goto tr147;
		case 84: goto tr79;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) < 48 ) {
		if ( 9 <= (*p) && (*p) <= 13 )
			goto tr79;
	} else if ( (*p) > 49 ) {
		if ( (*p) > 53 ) {
			if ( 54 <= (*p) && (*p) <= 57 )
				goto tr92;
		} else if ( (*p) >= 51 )
			goto tr91;
	} else
		goto tr146;
	goto tr1;
case 134:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) > 53 ) {
		if ( 54 <= (*p) && (*p) <= 57 )
			goto tr141;
	} else if ( (*p) >= 48 )
		goto tr148;
	goto tr1;
case 135:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) < 48 ) {
		if ( 44 <= (*p) && (*p) <= 46 )
			goto tr26;
	} else if ( (*p) > 53 ) {
		if ( 54 <= (*p) && (*p) <= 57 )
			goto tr76;
	} else
		goto tr149;
	goto tr1;
case 136:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) > 53 ) {
		if ( 54 <= (*p) && (*p) <= 57 )
			goto tr76;
	} else if ( (*p) >= 48 )
		goto tr114;
	goto tr1;
case 137:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 52: goto tr150;
		case 53: goto tr93;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) > 51 ) {
		if ( 54 <= (*p) && (*p) <= 57 )
			goto tr78;
	} else if ( (*p) >= 48 )
		goto tr148;
	goto tr1;
case 138:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 48: goto tr151;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) > 46 ) {
		if ( 49 <= (*p) && (*p) <= 57 )
			goto tr76;
	} else if ( (*p) >= 44 )
		goto tr26;
	goto tr1;
case 139:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 48: goto tr129;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) > 53 ) {
		if ( 54 <= (*p) && (*p) <= 57 )
			goto tr65;
	} else if ( (*p) >= 49 )
		goto tr77;
	goto tr1;
case 140:
	if ( (*p) == 45 )
		goto tr56;
	if ( (*p) > 50 ) {
		if ( 51 <= (*p) && (*p) <= 57 )
			goto tr152;
	} else if ( (*p) >= 48 )
		goto tr72;
	goto tr1;
case 141:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 58: goto tr19;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) > 53 ) {
		if ( 54 <= (*p) && (*p) <= 57 )
			goto tr75;
	} else if ( (*p) >= 48 )
		goto tr74;
	goto tr1;
case 142:
	switch( (*p) ) {
		case 45: goto tr56;
		case 52: goto tr153;
	}
	if ( (*p) > 51 ) {
		if ( 53 <= (*p) && (*p) <= 57 )
			goto tr154;
	} else if ( (*p) >= 48 )
		goto tr152;
	goto tr1;
case 143:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 48: goto tr155;
		case 58: goto tr31;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( 49 <= (*p) && (*p) <= 57 )
		goto tr75;
	goto tr1;
case 144:
	switch( (*p) ) {
		case 10: goto tr80;
		case 32: goto tr79;
		case 45: goto tr56;
		case 48: goto tr156;
		case 49: goto tr99;
		case 50: goto tr100;
		case 84: goto tr79;
	}
	if ( (*p) > 13 ) {
		if ( 51 <= (*p) && (*p) <= 57 )
			goto tr65;
	} else if ( (*p) >= 9 )
		goto tr79;
	goto tr1;
case 145:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 48: goto tr157;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( 49 <= (*p) && (*p) <= 57 )
		goto tr92;
	goto tr1;
case 146:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 48: goto tr158;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) > 53 ) {
		if ( 54 <= (*p) && (*p) <= 57 )
			goto tr65;
	} else if ( (*p) >= 49 )
		goto tr73;
	goto tr1;
case 147:
	switch( (*p) ) {
		case 10: goto tr18;
		case 45: goto tr56;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) > 46 ) {
		if ( 48 <= (*p) && (*p) <= 57 )
			goto tr76;
	} else if ( (*p) >= 44 )
		goto tr37;
	goto tr1;
case 148:
	if ( (*p) == 45 )
		goto tr56;
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr75;
	goto tr1;
case 149:
	switch( (*p) ) {
		case 45: goto tr56;
		case 54: goto tr159;
	}
	if ( (*p) > 53 ) {
		if ( 55 <= (*p) && (*p) <= 57 )
			goto tr65;
	} else if ( (*p) >= 48 )
		goto tr154;
	goto tr1;
case 150:
	if ( (*p) == 45 )
		goto tr56;
	if ( (*p) > 54 ) {
		if ( 55 <= (*p) && (*p) <= 57 )
			goto tr65;
	} else if ( (*p) >= 48 )
		goto tr75;
	goto tr1;
case 151:
	switch( (*p) ) {
		case 10: goto tr0;
		case 48: goto tr160;
		case 49: goto tr161;
		case 50: goto tr162;
		case 51: goto tr163;
		case 84: goto tr165;
	}
	if ( 52 <= (*p) && (*p) <= 57 )
		goto tr164;
	goto tr1;
case 152:
	if ( (*p) == 89 )
		goto tr167;
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr166;
	goto tr1;
case 153:
	switch( (*p) ) {
		case 68: goto tr169;
		case 77: goto tr170;
		case 89: goto tr167;
	}
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr168;
	goto tr1;
case 154:
	if ( (*p) == 89 )
		goto tr167;
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr168;
	goto tr1;
case 155:
	switch( (*p) ) {
		case 10: goto tr0;
		case 48: goto tr171;
		case 49: goto tr172;
		case 50: goto tr173;
		case 51: goto tr174;
		case 84: goto tr165;
	}
	goto tr1;
case 156:
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr175;
	goto tr1;
case 157:
	switch( (*p) ) {
		case 68: goto tr169;
		case 77: goto tr170;
	}
	goto tr1;
case 158:
	switch( (*p) ) {
		case 10: goto tr0;
		case 84: goto tr165;
	}
	goto tr1;
case 159:
	if ( (*p) == 50 )
		goto tr177;
	if ( (*p) > 49 ) {
		if ( 51 <= (*p) && (*p) <= 53 )
			goto tr178;
	} else if ( (*p) >= 48 )
		goto tr176;
	goto tr1;
case 160:
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr179;
	goto tr1;
case 161:
	switch( (*p) ) {
		case 46: goto tr180;
		case 72: goto tr181;
		case 77: goto tr182;
		case 83: goto tr183;
	}
	goto tr1;
case 162:
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr184;
	goto tr1;
case 163:
	if ( (*p) == 83 )
		goto tr183;
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr185;
	goto tr1;
case 164:
	if ( (*p) == 83 )
		goto tr183;
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr186;
	goto tr1;
case 165:
	if ( (*p) == 83 )
		goto tr183;
	goto tr1;
case 166:
	if ( (*p) == 10 )
		goto tr0;
	goto tr1;
case 167:
	if ( (*p) == 10 )
		goto tr0;
	if ( 48 <= (*p) && (*p) <= 53 )
		goto tr178;
	goto tr1;
case 168:
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr187;
	goto tr1;
case 169:
	switch( (*p) ) {
		case 46: goto tr180;
		case 77: goto tr182;
		case 83: goto tr183;
	}
	goto tr1;
case 170:
	if ( (*p) == 10 )
		goto tr0;
	if ( 48 <= (*p) && (*p) <= 53 )
		goto tr188;
	goto tr1;
case 171:
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr189;
	goto tr1;
case 172:
	switch( (*p) ) {
		case 46: goto tr180;
		case 83: goto tr183;
	}
	goto tr1;
case 173:
	if ( (*p) > 51 ) {
		if ( 52 <= (*p) && (*p) <= 57 )
			goto tr187;
	} else if ( (*p) >= 48 )
		goto tr179;
	goto tr1;
case 174:
	switch( (*p) ) {
		case 10: goto tr0;
		case 51: goto tr174;
		case 84: goto tr165;
	}
	if ( 48 <= (*p) && (*p) <= 50 )
		goto tr173;
	goto tr1;
case 175:
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr190;
	goto tr1;
case 176:
	if ( (*p) == 68 )
		goto tr169;
	goto tr1;
case 177:
	if ( (*p) == 48 )
		goto tr190;
	goto tr1;
case 178:
	if ( (*p) > 49 ) {
		if ( 50 <= (*p) && (*p) <= 57 )
			goto tr190;
	} else if ( (*p) >= 48 )
		goto tr175;
	goto tr1;
case 179:
	if ( (*p) == 89 )
		goto tr167;
	if ( (*p) > 49 ) {
		if ( 50 <= (*p) && (*p) <= 57 )
			goto tr191;
	} else if ( (*p) >= 48 )
		goto tr166;
	goto tr1;
case 180:
	switch( (*p) ) {
		case 68: goto tr169;
		case 89: goto tr167;
	}
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr168;
	goto tr1;
case 181:
	if ( (*p) == 89 )
		goto tr167;
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr191;
	goto tr1;
case 182:
	switch( (*p) ) {
		case 48: goto tr191;
		case 89: goto tr167;
	}
	if ( 49 <= (*p) && (*p) <= 57 )
		goto tr168;
	goto tr1;
case 183:
	switch( (*p) ) {
		case 10: goto tr10;
		case 32: goto tr9;
		case 48: goto tr192;
		case 49: goto tr193;
		case 50: goto tr194;
		case 51: goto tr195;
		case 84: goto tr9;
	}
	if ( (*p) > 13 ) {
		if ( 52 <= (*p) && (*p) <= 57 )
			goto tr196;
	} else if ( (*p) >= 9 )
		goto tr9;
	goto tr1;
case 184:
	switch( (*p) ) {
		case 48: goto tr197;
		case 89: goto tr199;
	}
	if ( 49 <= (*p) && (*p) <= 57 )
		goto tr198;
	goto tr1;
case 185:
	switch( (*p) ) {
		case 10: goto tr18;
		case 48: goto tr200;
		case 58: goto tr19;
		case 68: goto tr202;
		case 77: goto tr203;
		case 89: goto tr199;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( 49 <= (*p) && (*p) <= 57 )
		goto tr201;
	goto tr1;
case 186:
	if ( (*p) == 89 )
		goto tr199;
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr200;
	goto tr1;
case 187:
	switch( (*p) ) {
		case 10: goto tr0;
		case 45: goto tr204;
		case 84: goto tr6;
	}
	goto tr1;
case 188:
	switch( (*p) ) {
		case 48: goto tr205;
		case 49: goto tr206;
		case 50: goto tr207;
		case 51: goto tr208;
	}
	goto tr1;
case 189:
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr209;
	goto tr1;
case 190:
	switch( (*p) ) {
		case 68: goto tr202;
		case 77: goto tr203;
	}
	goto tr1;
case 191:
	switch( (*p) ) {
		case 10: goto tr0;
		case 84: goto tr6;
	}
	goto tr1;
case 192:
	if ( (*p) == 45 )
		goto tr210;
	goto tr1;
case 193:
	if ( (*p) == 50 )
		goto tr212;
	if ( (*p) > 49 ) {
		if ( 51 <= (*p) && (*p) <= 53 )
			goto tr213;
	} else if ( (*p) >= 48 )
		goto tr211;
	goto tr1;
case 194:
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr214;
	goto tr1;
case 195:
	switch( (*p) ) {
		case 46: goto tr215;
		case 72: goto tr216;
		case 77: goto tr217;
		case 83: goto tr183;
	}
	goto tr1;
case 196:
	if ( (*p) == 45 )
		goto tr180;
	goto tr1;
case 197:
	switch( (*p) ) {
		case 10: goto tr0;
		case 45: goto tr218;
	}
	goto tr1;
case 198:
	if ( 48 <= (*p) && (*p) <= 53 )
		goto tr213;
	goto tr1;
case 199:
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr219;
	goto tr1;
case 200:
	switch( (*p) ) {
		case 46: goto tr215;
		case 77: goto tr217;
		case 83: goto tr183;
	}
	goto tr1;
case 201:
	switch( (*p) ) {
		case 10: goto tr0;
		case 45: goto tr220;
	}
	goto tr1;
case 202:
	if ( 48 <= (*p) && (*p) <= 53 )
		goto tr221;
	goto tr1;
case 203:
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr222;
	goto tr1;
case 204:
	switch( (*p) ) {
		case 46: goto tr215;
		case 83: goto tr183;
	}
	goto tr1;
case 205:
	if ( (*p) > 51 ) {
		if ( 52 <= (*p) && (*p) <= 57 )
			goto tr219;
	} else if ( (*p) >= 48 )
		goto tr214;
	goto tr1;
case 206:
	switch( (*p) ) {
		case 10: goto tr0;
		case 45: goto tr223;
		case 84: goto tr6;
	}
	goto tr1;
case 207:
	if ( (*p) == 51 )
		goto tr208;
	if ( 48 <= (*p) && (*p) <= 50 )
		goto tr207;
	goto tr1;
case 208:
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr224;
	goto tr1;
case 209:
	if ( (*p) == 68 )
		goto tr202;
	goto tr1;
case 210:
	if ( (*p) == 48 )
		goto tr224;
	goto tr1;
case 211:
	if ( (*p) > 49 ) {
		if ( 50 <= (*p) && (*p) <= 57 )
			goto tr224;
	} else if ( (*p) >= 48 )
		goto tr209;
	goto tr1;
case 212:
	switch( (*p) ) {
		case 10: goto tr10;
		case 32: goto tr9;
		case 50: goto tr226;
		case 84: goto tr9;
		case 89: goto tr199;
	}
	if ( (*p) < 48 ) {
		if ( 9 <= (*p) && (*p) <= 13 )
			goto tr9;
	} else if ( (*p) > 49 ) {
		if ( 51 <= (*p) && (*p) <= 57 )
			goto tr200;
	} else
		goto tr225;
	goto tr1;
case 213:
	if ( (*p) == 89 )
		goto tr199;
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr227;
	goto tr1;
case 214:
	switch( (*p) ) {
		case 10: goto tr18;
		case 58: goto tr19;
		case 89: goto tr199;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr200;
	goto tr1;
case 215:
	switch( (*p) ) {
		case 52: goto tr228;
		case 89: goto tr199;
	}
	if ( (*p) > 51 ) {
		if ( 53 <= (*p) && (*p) <= 57 )
			goto tr200;
	} else if ( (*p) >= 48 )
		goto tr227;
	goto tr1;
case 216:
	switch( (*p) ) {
		case 10: goto tr18;
		case 58: goto tr31;
		case 89: goto tr199;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr200;
	goto tr1;
case 217:
	switch( (*p) ) {
		case 10: goto tr10;
		case 32: goto tr9;
		case 45: goto tr43;
		case 50: goto tr230;
		case 58: goto tr19;
		case 68: goto tr202;
		case 77: goto tr203;
		case 84: goto tr9;
		case 89: goto tr199;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) < 48 ) {
		if ( 9 <= (*p) && (*p) <= 13 )
			goto tr9;
	} else if ( (*p) > 49 ) {
		if ( 51 <= (*p) && (*p) <= 57 )
			goto tr201;
	} else
		goto tr229;
	goto tr1;
case 218:
	switch( (*p) ) {
		case 10: goto tr10;
		case 32: goto tr9;
		case 50: goto tr232;
		case 84: goto tr9;
		case 89: goto tr199;
	}
	if ( (*p) < 48 ) {
		if ( 9 <= (*p) && (*p) <= 13 )
			goto tr9;
	} else if ( (*p) > 49 ) {
		if ( 51 <= (*p) && (*p) <= 57 )
			goto tr227;
	} else
		goto tr231;
	goto tr1;
case 219:
	switch( (*p) ) {
		case 10: goto tr18;
		case 58: goto tr19;
		case 89: goto tr199;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr227;
	goto tr1;
case 220:
	switch( (*p) ) {
		case 10: goto tr18;
		case 52: goto tr228;
		case 58: goto tr19;
		case 89: goto tr199;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) > 51 ) {
		if ( 53 <= (*p) && (*p) <= 57 )
			goto tr200;
	} else if ( (*p) >= 48 )
		goto tr227;
	goto tr1;
case 221:
	switch( (*p) ) {
		case 10: goto tr10;
		case 32: goto tr9;
		case 50: goto tr232;
		case 51: goto tr227;
		case 52: goto tr228;
		case 84: goto tr9;
		case 89: goto tr199;
	}
	if ( (*p) < 48 ) {
		if ( 9 <= (*p) && (*p) <= 13 )
			goto tr9;
	} else if ( (*p) > 49 ) {
		if ( 53 <= (*p) && (*p) <= 57 )
			goto tr200;
	} else
		goto tr231;
	goto tr1;
case 222:
	switch( (*p) ) {
		case 50: goto tr233;
		case 89: goto tr199;
	}
	if ( (*p) > 49 ) {
		if ( 51 <= (*p) && (*p) <= 57 )
			goto tr234;
	} else if ( (*p) >= 48 )
		goto tr198;
	goto tr1;
case 223:
	switch( (*p) ) {
		case 10: goto tr10;
		case 32: goto tr9;
		case 45: goto tr43;
		case 50: goto tr230;
		case 58: goto tr19;
		case 68: goto tr202;
		case 84: goto tr9;
		case 89: goto tr199;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( (*p) < 48 ) {
		if ( 9 <= (*p) && (*p) <= 13 )
			goto tr9;
	} else if ( (*p) > 49 ) {
		if ( 51 <= (*p) && (*p) <= 57 )
			goto tr201;
	} else
		goto tr229;
	goto tr1;
case 224:
	switch( (*p) ) {
		case 10: goto tr18;
		case 58: goto tr19;
		case 68: goto tr202;
		case 89: goto tr199;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr201;
	goto tr1;
case 225:
	switch( (*p) ) {
		case 52: goto tr235;
		case 89: goto tr199;
	}
	if ( (*p) > 51 ) {
		if ( 53 <= (*p) && (*p) <= 57 )
			goto tr236;
	} else if ( (*p) >= 48 )
		goto tr234;
	goto tr1;
case 226:
	switch( (*p) ) {
		case 10: goto tr18;
		case 58: goto tr31;
		case 68: goto tr202;
		case 89: goto tr199;
		case 90: goto tr20;
		case 122: goto tr20;
	}
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr201;
	goto tr1;
case 227:
	switch( (*p) ) {
		case 68: goto tr202;
		case 89: goto tr199;
	}
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr201;
	goto tr1;
case 228:
	switch( (*p) ) {
		case 48: goto tr236;
		case 54: goto tr238;
		case 89: goto tr199;
	}
	if ( (*p) > 53 ) {
		if ( 55 <= (*p) && (*p) <= 57 )
			goto tr200;
	} else if ( (*p) >= 49 )
		goto tr237;
	goto tr1;
case 229:
	if ( (*p) == 89 )
		goto tr199;
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr201;
	goto tr1;
case 230:
	if ( (*p) == 89 )
		goto tr199;
	if ( (*p) > 54 ) {
		if ( 55 <= (*p) && (*p) <= 57 )
			goto tr200;
	} else if ( (*p) >= 48 )
		goto tr201;
	goto tr1;
case 231:
	switch( (*p) ) {
		case 45: goto tr239;
		case 48: goto tr160;
		case 49: goto tr161;
		case 50: goto tr162;
		case 51: goto tr163;
		case 84: goto tr240;
	}
	if ( 52 <= (*p) && (*p) <= 57 )
		goto tr164;
	goto tr1;
case 232:
	switch( (*p) ) {
		case 48: goto tr241;
		case 49: goto tr242;
		case 50: goto tr243;
		case 51: goto tr244;
	}
	if ( 52 <= (*p) && (*p) <= 57 )
		goto tr196;
	goto tr1;
case 233:
	if ( (*p) == 89 )
		goto tr199;
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr245;
	goto tr1;
case 234:
	switch( (*p) ) {
		case 68: goto tr202;
		case 77: goto tr203;
		case 89: goto tr199;
	}
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr200;
	goto tr1;
case 235:
	if ( (*p) == 89 )
		goto tr199;
	if ( (*p) > 49 ) {
		if ( 50 <= (*p) && (*p) <= 57 )
			goto tr246;
	} else if ( (*p) >= 48 )
		goto tr245;
	goto tr1;
case 236:
	switch( (*p) ) {
		case 68: goto tr202;
		case 89: goto tr199;
	}
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr200;
	goto tr1;
case 237:
	if ( (*p) == 89 )
		goto tr199;
	if ( 48 <= (*p) && (*p) <= 57 )
		goto tr246;
	goto tr1;
case 238:
	switch( (*p) ) {
		case 48: goto tr246;
		case 89: goto tr199;
	}
	if ( 49 <= (*p) && (*p) <= 57 )
		goto tr200;
	goto tr1;
case 239:
	switch( (*p) ) {
		case 45: goto tr210;
		case 50: goto tr177;
	}
	if ( (*p) > 49 ) {
		if ( 51 <= (*p) && (*p) <= 53 )
			goto tr178;
	} else if ( (*p) >= 48 )
		goto tr176;
	goto tr1;
	}

	tr1: cs = 0; goto _again;
	tr2: cs = 2; goto f1;
	tr7: cs = 3; goto f2;
	tr56: cs = 3; goto f16;
	tr9: cs = 4; goto _again;
	tr15: cs = 5; goto f3;
	tr17: cs = 6; goto f5;
	tr19: cs = 7; goto _again;
	tr21: cs = 8; goto f3;
	tr22: cs = 9; goto f7;
	tr23: cs = 10; goto _again;
	tr24: cs = 11; goto f3;
	tr25: cs = 12; goto f8;
	tr26: cs = 13; goto _again;
	tr27: cs = 14; goto f9;
	tr28: cs = 15; goto f10;
	tr29: cs = 16; goto f10;
	tr20: cs = 17; goto f6;
	tr16: cs = 18; goto f3;
	tr30: cs = 19; goto f5;
	tr31: cs = 20; goto _again;
	tr32: cs = 21; goto f3;
	tr33: cs = 22; goto f7;
	tr34: cs = 23; goto _again;
	tr35: cs = 24; goto f3;
	tr36: cs = 25; goto f8;
	tr37: cs = 26; goto _again;
	tr38: cs = 27; goto f9;
	tr39: cs = 28; goto f10;
	tr11: cs = 29; goto f3;
	tr40: cs = 30; goto f5;
	tr42: cs = 31; goto f12;
	tr49: cs = 31; goto f14;
	tr41: cs = 32; goto f11;
	tr43: cs = 33; goto _again;
	tr46: cs = 34; goto f3;
	tr47: cs = 35; goto f3;
	tr48: cs = 36; goto f3;
	tr44: cs = 37; goto f13;
	tr50: cs = 38; goto f15;
	tr51: cs = 39; goto f15;
	tr45: cs = 40; goto f13;
	tr12: cs = 41; goto f3;
	tr52: cs = 42; goto f5;
	tr13: cs = 43; goto f3;
	tr53: cs = 44; goto f5;
	tr54: cs = 45; goto _again;
	tr14: cs = 46; goto f3;
	tr55: cs = 47; goto _again;
	tr4: cs = 48; goto f3;
	tr57: cs = 49; goto _again;
	tr58: cs = 50; goto _again;
	tr59: cs = 51; goto f16;
	tr60: cs = 52; goto _again;
	tr66: cs = 53; goto f3;
	tr69: cs = 54; goto _again;
	tr70: cs = 55; goto f17;
	tr67: cs = 56; goto f3;
	tr68: cs = 57; goto f3;
	tr61: cs = 58; goto f3;
	tr71: cs = 59; goto f5;
	tr73: cs = 60; goto f3;
	tr76: cs = 61; goto f7;
	tr77: cs = 62; goto f3;
	tr78: cs = 63; goto f8;
	tr65: cs = 64; goto _again;
	tr74: cs = 65; goto f13;
	tr79: cs = 66; goto _again;
	tr83: cs = 67; goto f3;
	tr85: cs = 68; goto f5;
	tr86: cs = 69; goto f3;
	tr87: cs = 70; goto f7;
	tr84: cs = 71; goto f3;
	tr88: cs = 72; goto f5;
	tr89: cs = 73; goto f3;
	tr90: cs = 74; goto f7;
	tr81: cs = 75; goto f18;
	tr91: cs = 76; goto f19;
	tr93: cs = 77; goto f20;
	tr92: cs = 78; goto f5;
	tr82: cs = 79; goto f18;
	tr94: cs = 80; goto f15;
	tr95: cs = 81; goto f21;
	tr96: cs = 82; goto f7;
	tr97: cs = 83; goto f3;
	tr98: cs = 84; goto f8;
	tr75: cs = 85; goto f12;
	tr99: cs = 86; goto f3;
	tr100: cs = 87; goto f3;
	tr101: cs = 88; goto f5;
	tr102: cs = 89; goto f3;
	tr72: cs = 90; goto f11;
	tr103: cs = 91; goto f22;
	tr107: cs = 92; goto f23;
	tr111: cs = 93; goto f19;
	tr112: cs = 94; goto f26;
	tr114: cs = 95; goto f28;
	tr115: cs = 96; goto f20;
	tr113: cs = 97; goto f27;
	tr108: cs = 98; goto f24;
	tr116: cs = 99; goto f15;
	tr118: cs = 100; goto f29;
	tr120: cs = 101; goto f18;
	tr121: cs = 102; goto f31;
	tr119: cs = 103; goto f30;
	tr122: cs = 104; goto f3;
	tr117: cs = 105; goto f15;
	tr123: cs = 106; goto f32;
	tr124: cs = 107; goto f28;
	tr125: cs = 108; goto f33;
	tr126: cs = 109; goto f21;
	tr109: cs = 110; goto f24;
	tr127: cs = 111; goto f15;
	tr128: cs = 112; goto f34;
	tr129: cs = 113; goto f18;
	tr110: cs = 114; goto f25;
	tr130: cs = 115; goto f3;
	tr131: cs = 116; goto f3;
	tr132: cs = 117; goto f35;
	tr133: cs = 118; goto f3;
	tr134: cs = 119; goto f36;
	tr104: cs = 120; goto f22;
	tr105: cs = 121; goto f22;
	tr135: cs = 122; goto f37;
	tr137: cs = 123; goto f3;
	tr140: cs = 124; goto f39;
	tr142: cs = 125; goto f3;
	tr143: cs = 126; goto f27;
	tr141: cs = 127; goto f40;
	tr138: cs = 128; goto f3;
	tr139: cs = 129; goto f3;
	tr144: cs = 130; goto f41;
	tr136: cs = 131; goto f38;
	tr106: cs = 132; goto f22;
	tr145: cs = 133; goto f42;
	tr146: cs = 134; goto f15;
	tr148: cs = 135; goto f43;
	tr149: cs = 136; goto f18;
	tr147: cs = 137; goto f15;
	tr150: cs = 138; goto f44;
	tr151: cs = 139; goto f28;
	tr62: cs = 140; goto f3;
	tr152: cs = 141; goto f5;
	tr63: cs = 142; goto f3;
	tr153: cs = 143; goto f5;
	tr155: cs = 144; goto f13;
	tr156: cs = 145; goto f18;
	tr157: cs = 146; goto f19;
	tr158: cs = 147; goto f20;
	tr154: cs = 148; goto _again;
	tr64: cs = 149; goto f3;
	tr159: cs = 150; goto _again;
	tr8: cs = 151; goto _again;
	tr160: cs = 152; goto f3;
	tr166: cs = 153; goto _again;
	tr168: cs = 154; goto _again;
	tr164: cs = 154; goto f3;
	tr167: cs = 155; goto f45;
	tr171: cs = 156; goto f3;
	tr175: cs = 157; goto _again;
	tr169: cs = 158; goto f46;
	tr165: cs = 159; goto _again;
	tr176: cs = 160; goto f3;
	tr179: cs = 161; goto _again;
	tr180: cs = 162; goto _again;
	tr184: cs = 163; goto _again;
	tr185: cs = 164; goto _again;
	tr186: cs = 165; goto _again;
	tr183: cs = 166; goto f50;
	tr181: cs = 167; goto f48;
	tr178: cs = 168; goto f3;
	tr187: cs = 169; goto _again;
	tr182: cs = 170; goto f49;
	tr188: cs = 171; goto f3;
	tr189: cs = 172; goto _again;
	tr177: cs = 173; goto f3;
	tr170: cs = 174; goto f47;
	tr173: cs = 175; goto f3;
	tr190: cs = 176; goto _again;
	tr174: cs = 177; goto f3;
	tr172: cs = 178; goto f3;
	tr161: cs = 179; goto f3;
	tr191: cs = 180; goto _again;
	tr162: cs = 181; goto f3;
	tr163: cs = 182; goto f3;
	tr3: cs = 183; goto f2;
	tr192: cs = 184; goto f3;
	tr197: cs = 185; goto f5;
	tr200: cs = 186; goto _again;
	tr196: cs = 186; goto f3;
	tr199: cs = 187; goto f45;
	tr204: cs = 188; goto _again;
	tr205: cs = 189; goto f3;
	tr209: cs = 190; goto _again;
	tr202: cs = 191; goto f46;
	tr6: cs = 192; goto _again;
	tr210: cs = 193; goto _again;
	tr211: cs = 194; goto f3;
	tr214: cs = 195; goto _again;
	tr215: cs = 196; goto _again;
	tr216: cs = 197; goto f48;
	tr218: cs = 198; goto _again;
	tr213: cs = 199; goto f3;
	tr219: cs = 200; goto _again;
	tr217: cs = 201; goto f49;
	tr220: cs = 202; goto _again;
	tr221: cs = 203; goto f3;
	tr222: cs = 204; goto _again;
	tr212: cs = 205; goto f3;
	tr203: cs = 206; goto f47;
	tr223: cs = 207; goto _again;
	tr207: cs = 208; goto f3;
	tr224: cs = 209; goto _again;
	tr208: cs = 210; goto f3;
	tr206: cs = 211; goto f3;
	tr201: cs = 212; goto f12;
	tr225: cs = 213; goto f3;
	tr227: cs = 214; goto f5;
	tr226: cs = 215; goto f3;
	tr228: cs = 216; goto f5;
	tr198: cs = 217; goto f11;
	tr229: cs = 218; goto f13;
	tr231: cs = 219; goto f15;
	tr232: cs = 220; goto f15;
	tr230: cs = 221; goto f13;
	tr193: cs = 222; goto f3;
	tr233: cs = 223; goto f11;
	tr234: cs = 224; goto f5;
	tr194: cs = 225; goto f3;
	tr235: cs = 226; goto f5;
	tr236: cs = 227; goto _again;
	tr195: cs = 228; goto f3;
	tr237: cs = 229; goto _again;
	tr238: cs = 230; goto _again;
	tr5: cs = 231; goto _again;
	tr239: cs = 232; goto _again;
	tr241: cs = 233; goto f3;
	tr245: cs = 234; goto _again;
	tr242: cs = 235; goto f3;
	tr246: cs = 236; goto _again;
	tr243: cs = 237; goto f3;
	tr244: cs = 238; goto f3;
	tr240: cs = 239; goto _again;
	tr0: cs = 240; goto f0;
	tr18: cs = 240; goto f4;
	tr10: cs = 241; goto f4;
	tr80: cs = 242; goto f4;

	f3: _acts = _date_machine_actions + 1; goto execFuncs;
	f4: _acts = _date_machine_actions + 3; goto execFuncs;
	f0: _acts = _date_machine_actions + 5; goto execFuncs;
	f16: _acts = _date_machine_actions + 7; goto execFuncs;
	f17: _acts = _date_machine_actions + 9; goto execFuncs;
	f14: _acts = _date_machine_actions + 11; goto execFuncs;
	f12: _acts = _date_machine_actions + 13; goto execFuncs;
	f5: _acts = _date_machine_actions + 15; goto execFuncs;
	f7: _acts = _date_machine_actions + 17; goto execFuncs;
	f8: _acts = _date_machine_actions + 19; goto execFuncs;
	f10: _acts = _date_machine_actions + 21; goto execFuncs;
	f6: _acts = _date_machine_actions + 23; goto execFuncs;
	f45: _acts = _date_machine_actions + 25; goto execFuncs;
	f47: _acts = _date_machine_actions + 27; goto execFuncs;
	f46: _acts = _date_machine_actions + 29; goto execFuncs;
	f48: _acts = _date_machine_actions + 31; goto execFuncs;
	f49: _acts = _date_machine_actions + 33; goto execFuncs;
	f50: _acts = _date_machine_actions + 35; goto execFuncs;
	f2: _acts = _date_machine_actions + 37; goto execFuncs;
	f22: _acts = _date_machine_actions + 40; goto execFuncs;
	f15: _acts = _date_machine_actions + 43; goto execFuncs;
	f18: _acts = _date_machine_actions + 46; goto execFuncs;
	f20: _acts = _date_machine_actions + 49; goto execFuncs;
	f9: _acts = _date_machine_actions + 52; goto execFuncs;
	f11: _acts = _date_machine_actions + 55; goto execFuncs;
	f38: _acts = _date_machine_actions + 58; goto execFuncs;
	f13: _acts = _date_machine_actions + 61; goto execFuncs;
	f19: _acts = _date_machine_actions + 64; goto execFuncs;
	f40: _acts = _date_machine_actions + 67; goto execFuncs;
	f28: _acts = _date_machine_actions + 70; goto execFuncs;
	f27: _acts = _date_machine_actions + 73; goto execFuncs;
	f21: _acts = _date_machine_actions + 76; goto execFuncs;
	f41: _acts = _date_machine_actions + 79; goto execFuncs;
	f36: _acts = _date_machine_actions + 82; goto execFuncs;
	f23: _acts = _date_machine_actions + 85; goto execFuncs;
	f26: _acts = _date_machine_actions + 89; goto execFuncs;
	f44: _acts = _date_machine_actions + 93; goto execFuncs;
	f33: _acts = _date_machine_actions + 97; goto execFuncs;
	f1: _acts = _date_machine_actions + 101; goto execFuncs;
	f42: _acts = _date_machine_actions + 105; goto execFuncs;
	f25: _acts = _date_machine_actions + 109; goto execFuncs;
	f37: _acts = _date_machine_actions + 113; goto execFuncs;
	f43: _acts = _date_machine_actions + 117; goto execFuncs;
	f30: _acts = _date_machine_actions + 121; goto execFuncs;
	f39: _acts = _date_machine_actions + 125; goto execFuncs;
	f31: _acts = _date_machine_actions + 129; goto execFuncs;
	f34: _acts = _date_machine_actions + 133; goto execFuncs;
	f35: _acts = _date_machine_actions + 137; goto execFuncs;
	f32: _acts = _date_machine_actions + 141; goto execFuncs;
	f24: _acts = _date_machine_actions + 146; goto execFuncs;
	f29: _acts = _date_machine_actions + 151; goto execFuncs;

execFuncs:
	_nacts = *_acts++;
	while ( _nacts-- > 0 ) {
		switch ( *_acts++ ) {
	case 0:
#line 51 "iso8601.rl"
	{
	    ts = p;
	  }
	break;
	case 1:
#line 56 "iso8601.rl"
	{
	    *stat = DATETIME_MATCH;
	  }
	break;
	case 2:
#line 61 "iso8601.rl"
	{
	    *stat = DURATION_MATCH;
	  }
	break;
	case 3:
#line 66 "iso8601.rl"
	{
	    dtObj->sign_of_year = (*p);
	  }
	break;
	case 4:
#line 71 "iso8601.rl"
	{
	    duObj->sign = (*p);
	  }
	break;
	case 5:
#line 76 "iso8601.rl"
	{
	    te = p+1;                       
	    char _year[MAX_BUFFER_LENGTH] = {0};
	    strncpy( _year, ts, te-ts);
	    _year[MAX_BUFFER_LENGTH-1] = '\0';
	    dtObj->year = atoi(_year);
	  }
	break;
	case 6:
#line 85 "iso8601.rl"
	{
	    te = p+1;
	    char _month[3] = {0};
	    strncpy( _month, ts, te-ts);
	    _month[2] = '\0';
	    dtObj->month = atoi(_month);
	  }
	break;
	case 7:
#line 94 "iso8601.rl"
	{
	    te = p+1;
	    char _day[3] = {0};
	    strncpy( _day, ts, te-ts);
	    _day[2] = '\0';
	    dtObj->day = atoi(_day);
	    dtObj->flag_365type_day = 0;
	  }
	break;
	case 8:
#line 104 "iso8601.rl"
	{
	    te = p+1;
	    char _day[4] = {0};
	    strncpy( _day, ts, te-ts);
	    _day[3] = '\0';
	    dtObj->day = atoi(_day);
	    dtObj->flag_365type_day = 1;
	  }
	break;
	case 9:
#line 114 "iso8601.rl"
	{
	    te = p+1;
	    char _hour[3] = {0};
	    strncpy( _hour, ts, te-ts);
	    _hour[2] = '\0';
	    dtObj->hour = atoi(_hour);
	  }
	break;
	case 10:
#line 123 "iso8601.rl"
	{
	    te = p+1;
	    char _minute[3] = {0};
	    strncpy( _minute, ts, te-ts);
	    _minute[2] = '\0';
	    dtObj->minute = atoi(_minute);
	  }
	break;
	case 11:
#line 132 "iso8601.rl"
	{
	    te = p+1;
	    char _second[3] = {0};
	    strncpy( _second, ts, te-ts);
	    _second[2] = '\0';
	    dtObj->second = atoi(_second);                
	  }
	break;
	case 12:
#line 141 "iso8601.rl"
	{
	    te = p+1;
	    char _ms[4] = {0};
	    strncpy( _ms, ts, te-ts);
	    _ms[3] = '\0';
	    dtObj->ms = atoi(_ms);
	  }
	break;
	case 13:
#line 150 "iso8601.rl"
	{
	    dtObj->timeZoneOffSet = (*p);
	  }
	break;
	case 14:
#line 155 "iso8601.rl"
	{
	    te = p;                 
	    char _du_year[1000] = {0};
	    strncpy( _du_year, ts, te-ts);
	    _du_year[999] = '\0';
	    duObj->year = atoi(_du_year);
	  }
	break;
	case 15:
#line 164 "iso8601.rl"
	{
	    te = p;
	    char _du_month[3] = {0};
	    strncpy( _du_month, ts, te-ts);
	    _du_month[2] = '\0';
	    duObj->month = atoi(_du_month);
	  }
	break;
	case 16:
#line 173 "iso8601.rl"
	{
	    te = p;
	    char _du_day[3] = {0};
	    strncpy( _du_day, ts, te-ts);
	    _du_day[2] = '\0';
	    duObj->day = atoi(_du_day);     
	  }
	break;
	case 17:
#line 182 "iso8601.rl"
	{
	    te = p;
	    char _du_hour[3] = {0};
	    strncpy( _du_hour, ts, te-ts);
	    _du_hour[2] = '\0';
	    duObj->hour = atoi(_du_hour);
	  }
	break;
	case 18:
#line 191 "iso8601.rl"
	{
	    te = p;
	    char _du_minute[3] = {0};
	    strncpy( _du_minute, ts, te-ts);
	    _du_minute[2] = '\0';
	    duObj->minute = atoi(_du_minute);
	  }
	break;
	case 19:
#line 200 "iso8601.rl"
	{
	    te = p;
	    char _du_second[13] = {0};
	    char* _du_ms;
	    int _ms;
	    
	    strncpy( _du_second, ts, te-ts);
	    _du_second[12] = '\0';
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
#line 2929 "iso8601.c"
		}
	}
	goto _again;

_again:
	if ( cs == 0 )
		goto _out;
	if ( ++p != pe )
		goto _resume;
	_test_eof: {}
	_out: {}
	}

#line 514 "iso8601.rl"

    
};

/* Internal Function. */
static 
ISO8601_STATUS 
get_date_time(const char* buffer, struct iso8601_datetime* datetimeObj, struct iso8601_duration* durationObj)
  {
    /* Create a local buffer. */
    char buf[MAX_BUFFER_LENGTH];
    strncpy(buf,buffer,MAX_BUFFER_LENGTH);
    buf[MAX_BUFFER_LENGTH-1] = '\0';

    /* Success or Failure flag. */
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

    /*Ragel expects \n at the end of the string.*/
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
    if(stat == DATETIME_MATCH)
      {       
	/* Set sign of year. */
	if(dtObj.sign_of_year == '$')
	  datetimeObj->sign_of_year = '-';
	else
	  datetimeObj->sign_of_year = '+';

	/* Year. */
	datetimeObj->year = dtObj.year;

	/* If this is a 365 type day, set month to 0. */
	if(dtObj.flag_365type_day == 1)
	  {
	    datetimeObj->month  = 0;
	  }
	else
	  {
	    datetimeObj->month  = dtObj.month;
	  }

	/* Set rest. */
	datetimeObj->day = dtObj.day;               
	datetimeObj->hour = dtObj.hour;
	datetimeObj->minute = dtObj.minute;
	datetimeObj->second = dtObj.second;
	datetimeObj->ms = dtObj.ms;
	datetimeObj->timeZoneOffSet = dtObj.timeZoneOffSet;
      }               
    else if (stat == DURATION_MATCH)
      {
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
        /* stat = FAILURE  */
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
    struct iso8601_datetime* dummy_isoDtObj = new_iso8601_datetime('+',0,0,0,0,0,0,0,'Z');
    if ( dummy_isoDtObj == NULL)
      return FAILURE;

    stat = get_date_time(test_string, dummy_isoDtObj, dummy_isoDObj);

    deallocate_iso8601_datetime(dummy_isoDtObj);

    return stat;
  }


struct iso8601_datetime* 
new_iso8601_datetime( char _sign_of_year, int64_t _year, int _month, int _day, int _hour, int _minute, int _second, int64_t _ms, char _timeZoneOffSet )
  {
    struct iso8601_datetime* isoDtObj = NULL;
    isoDtObj = (struct iso8601_datetime*)malloc(sizeof(struct iso8601_datetime));
    if (isoDtObj == NULL)
	    return NULL;


    isoDtObj->sign_of_year = _sign_of_year;
    isoDtObj->year = _year;
    isoDtObj->month = _month;
    isoDtObj->day = _day;
    isoDtObj->hour = _hour;
    isoDtObj->minute = _minute;
    isoDtObj->second = _second;
    isoDtObj->ms = _ms;
    isoDtObj->timeZoneOffSet = _timeZoneOffSet;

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
new_iso8601_duration( char _sign, int64_t _year, int _month, int _day, int _hour, int _minute, int _second, int64_t _ms )
  {
    struct iso8601_duration* isoDObj = NULL;
    isoDObj = (struct iso8601_duration*)malloc(sizeof(struct iso8601_duration));
    if (isoDObj == NULL)
	    return NULL;

    isoDObj->sign = _sign;
    isoDObj->year = _year;
    isoDObj->month = _month;
    isoDObj->day = _day;
    isoDObj->hour = _hour;
    isoDObj->minute = _minute;
    isoDObj->second = _second;
    isoDObj->ms = _ms;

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
