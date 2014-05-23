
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
	17, 1, 18, 1, 19, 1, 20, 2, 
	0, 6, 2, 0, 9, 2, 0, 10, 
	2, 0, 11, 2, 0, 12, 2, 0, 
	13, 2, 3, 2, 2, 7, 10, 2, 
	8, 11, 2, 9, 0, 2, 10, 0, 
	2, 10, 12, 2, 11, 0, 2, 11, 
	12, 2, 12, 0, 2, 12, 10, 2, 
	12, 11, 3, 0, 10, 11, 3, 0, 
	11, 12, 3, 0, 12, 10, 3, 0, 
	12, 11, 3, 4, 0, 5, 3, 8, 
	0, 11, 3, 8, 10, 11, 3, 8, 
	11, 10, 3, 10, 0, 12, 3, 10, 
	11, 12, 3, 10, 12, 11, 3, 11, 
	0, 12, 3, 11, 12, 0, 3, 11, 
	12, 10, 4, 0, 11, 12, 10, 4, 
	8, 0, 10, 11, 4, 10, 0, 11, 
	12
};

static const short _date_machine_key_offsets[] = {
	0, 0, 7, 12, 22, 25, 27, 31, 
	33, 35, 39, 41, 43, 48, 50, 55, 
	60, 63, 64, 67, 71, 72, 73, 77, 
	78, 79, 84, 85, 89, 93, 96, 102, 
	111, 126, 130, 132, 134, 136, 147, 153, 
	160, 171, 175, 181, 186, 192, 194, 197, 
	199, 202, 205, 208, 215, 219, 222, 224, 
	232, 239, 243, 245, 247, 249, 259, 269, 
	273, 275, 277, 280, 282, 286, 296, 299, 
	307, 310, 318, 321, 333, 336, 338, 343, 
	345, 350, 353, 357, 358, 362, 370, 378, 
	386, 394, 404, 411, 420, 427, 431, 439, 
	451, 454, 460, 467, 471, 483, 495, 503, 
	511, 521, 529, 537, 547, 563, 571, 581, 
	589, 599, 609, 612, 622, 633, 642, 651, 
	660, 677, 684, 695, 702, 718, 721, 727, 
	738, 742, 751, 763, 777, 793, 797, 808, 
	812, 822, 832, 835, 841, 850, 866, 878, 
	894, 902, 912, 920, 930, 939, 948, 953, 
	962, 968, 976, 988, 995, 1004, 1012, 1015, 
	1021, 1026, 1035, 1043, 1051, 1057, 1058, 1067, 
	1073, 1077, 1080, 1087, 1096, 1098, 1102, 1106, 
	1108, 1109, 1116, 1121, 1128, 1133, 1138, 1143, 
	1146, 1157, 1166, 1174, 1178, 1180, 1184, 1192, 
	1198, 1204, 1207, 1217, 1223, 1231, 1241, 1248, 
	1257, 1259, 1263, 1267, 1269, 1270, 1279, 1288, 
	1290, 1294, 1298, 1300, 1305, 1310, 1321, 1330, 
	1339, 1348, 1356, 1364, 1364, 1367
};

static const char _date_machine_trans_keys[] = {
	36, 43, 45, 80, 112, 48, 57, 45, 
	80, 112, 48, 57, 10, 32, 48, 49, 
	50, 51, 84, 116, 9, 13, 50, 48, 
	49, 48, 57, 10, 58, 90, 122, 48, 
	53, 48, 57, 10, 58, 90, 122, 48, 
	53, 48, 57, 10, 44, 46, 90, 122, 
	48, 57, 10, 90, 122, 48, 57, 10, 
	90, 122, 48, 57, 10, 90, 122, 10, 
	52, 48, 51, 10, 58, 90, 122, 48, 
	48, 10, 58, 90, 122, 48, 48, 10, 
	44, 46, 90, 122, 48, 10, 48, 90, 
	122, 10, 48, 90, 122, 48, 49, 57, 
	10, 58, 90, 122, 49, 57, 10, 32, 
	50, 84, 116, 9, 13, 48, 49, 10, 
	32, 45, 50, 58, 84, 90, 116, 122, 
	9, 13, 48, 49, 51, 57, 48, 51, 
	49, 50, 49, 57, 48, 57, 48, 49, 
	10, 32, 50, 84, 116, 9, 13, 48, 
	49, 51, 57, 10, 58, 90, 122, 48, 
	57, 10, 52, 58, 90, 122, 48, 51, 
	10, 32, 50, 51, 52, 84, 116, 9, 
	13, 48, 49, 48, 50, 51, 57, 10, 
	58, 90, 122, 48, 57, 52, 48, 51, 
	53, 57, 10, 58, 90, 122, 48, 57, 
	48, 57, 54, 48, 53, 48, 54, 45, 
	48, 57, 45, 48, 57, 45, 48, 57, 
	45, 48, 49, 50, 51, 52, 57, 48, 
	49, 50, 51, 48, 49, 57, 49, 57, 
	10, 32, 50, 84, 9, 13, 48, 49, 
	10, 45, 50, 48, 49, 51, 57, 48, 
	51, 49, 50, 49, 57, 48, 57, 48, 
	49, 10, 32, 50, 84, 9, 13, 48, 
	49, 51, 57, 10, 32, 50, 51, 52, 
	84, 9, 13, 48, 49, 48, 50, 51, 
	57, 48, 57, 48, 57, 54, 48, 53, 
	48, 54, 45, 48, 49, 57, 10, 45, 
	48, 58, 90, 122, 49, 53, 54, 57, 
	45, 48, 57, 10, 45, 90, 122, 48, 
	53, 54, 57, 45, 48, 57, 10, 45, 
	90, 122, 44, 46, 48, 57, 45, 48, 
	57, 10, 32, 45, 50, 84, 116, 9, 
	13, 48, 49, 51, 57, 50, 48, 49, 
	48, 57, 10, 90, 122, 48, 53, 48, 
	57, 10, 90, 122, 48, 53, 52, 48, 
	51, 10, 48, 90, 122, 48, 10, 48, 
	90, 122, 10, 45, 90, 122, 48, 53, 
	54, 57, 10, 45, 90, 122, 48, 53, 
	54, 57, 10, 45, 90, 122, 44, 46, 
	48, 57, 10, 45, 90, 122, 48, 53, 
	54, 57, 10, 45, 52, 53, 90, 122, 
	48, 51, 54, 57, 10, 45, 48, 90, 
	122, 49, 57, 10, 45, 48, 90, 122, 
	44, 46, 49, 57, 10, 45, 48, 90, 
	122, 49, 57, 45, 48, 49, 57, 10, 
	45, 90, 122, 44, 46, 48, 57, 10, 
	32, 45, 50, 84, 116, 9, 13, 48, 
	49, 51, 57, 45, 48, 57, 45, 52, 
	48, 51, 53, 57, 10, 45, 48, 90, 
	122, 49, 57, 45, 48, 49, 57, 45, 
	48, 49, 50, 51, 58, 90, 122, 52, 
	53, 54, 57, 10, 32, 45, 48, 49, 
	50, 84, 116, 9, 13, 51, 57, 10, 
	45, 90, 122, 48, 53, 54, 57, 10, 
	45, 90, 122, 48, 53, 54, 57, 10, 
	45, 90, 122, 44, 46, 48, 53, 54, 
	57, 10, 45, 90, 122, 48, 53, 54, 
	57, 10, 45, 90, 122, 44, 46, 48, 
	57, 10, 45, 90, 122, 44, 46, 48, 
	53, 54, 57, 10, 32, 45, 50, 84, 
	90, 116, 122, 9, 13, 48, 49, 51, 
	53, 54, 57, 10, 45, 90, 122, 48, 
	53, 54, 57, 10, 45, 90, 122, 44, 
	46, 48, 53, 54, 57, 10, 45, 90, 
	122, 48, 53, 54, 57, 10, 45, 90, 
	122, 44, 46, 48, 53, 54, 57, 10, 
	45, 90, 122, 44, 46, 48, 53, 54, 
	57, 45, 48, 57, 10, 45, 52, 53, 
	90, 122, 48, 51, 54, 57, 10, 45, 
	48, 90, 122, 44, 46, 49, 53, 54, 
	57, 10, 45, 48, 90, 122, 49, 53, 
	54, 57, 10, 45, 48, 90, 122, 44, 
	46, 49, 57, 10, 45, 48, 90, 122, 
	44, 46, 49, 57, 10, 32, 45, 50, 
	51, 52, 53, 84, 90, 116, 122, 9, 
	13, 48, 49, 54, 57, 10, 45, 48, 
	90, 122, 49, 57, 10, 45, 48, 90, 
	122, 44, 46, 49, 53, 54, 57, 10, 
	45, 48, 90, 122, 49, 57, 10, 32, 
	45, 50, 84, 90, 116, 122, 9, 13, 
	48, 49, 51, 53, 54, 57, 45, 48, 
	57, 45, 52, 48, 51, 53, 57, 10, 
	45, 48, 90, 122, 44, 46, 49, 53, 
	54, 57, 45, 48, 49, 57, 10, 45, 
	48, 90, 122, 44, 46, 49, 57, 10, 
	32, 45, 50, 84, 116, 9, 13, 48, 
	49, 51, 57, 10, 32, 45, 50, 51, 
	52, 84, 116, 9, 13, 48, 49, 53, 
	57, 10, 32, 45, 48, 49, 50, 84, 
	90, 116, 122, 9, 13, 51, 53, 54, 
	57, 45, 48, 49, 57, 10, 45, 48, 
	90, 122, 44, 46, 49, 53, 54, 57, 
	45, 48, 49, 57, 10, 45, 90, 122, 
	44, 46, 48, 53, 54, 57, 10, 45, 
	90, 122, 44, 46, 48, 53, 54, 57, 
	45, 48, 57, 45, 52, 48, 51, 53, 
	57, 10, 45, 48, 90, 122, 44, 46, 
	49, 57, 10, 32, 45, 50, 84, 90, 
	116, 122, 9, 13, 48, 49, 51, 53, 
	54, 57, 10, 32, 45, 50, 84, 116, 
	9, 13, 48, 49, 51, 57, 10, 32, 
	45, 50, 84, 90, 116, 122, 9, 13, 
	48, 49, 51, 53, 54, 57, 10, 45, 
	90, 122, 48, 53, 54, 57, 10, 45, 
	90, 122, 44, 46, 48, 53, 54, 57, 
	10, 45, 90, 122, 48, 53, 54, 57, 
	10, 45, 52, 53, 90, 122, 48, 51, 
	54, 57, 10, 45, 48, 90, 122, 44, 
	46, 49, 57, 10, 45, 48, 90, 122, 
	49, 53, 54, 57, 45, 48, 50, 51, 
	57, 10, 45, 58, 90, 122, 48, 53, 
	54, 57, 45, 52, 48, 51, 53, 57, 
	10, 45, 48, 58, 90, 122, 49, 57, 
	10, 32, 45, 48, 49, 50, 84, 116, 
	9, 13, 51, 57, 10, 45, 48, 90, 
	122, 49, 57, 10, 45, 48, 90, 122, 
	49, 53, 54, 57, 10, 45, 90, 122, 
	44, 46, 48, 57, 45, 48, 57, 45, 
	54, 48, 53, 55, 57, 45, 48, 54, 
	55, 57, 10, 48, 49, 50, 51, 84, 
	116, 52, 57, 68, 77, 89, 100, 109, 
	121, 48, 57, 68, 77, 89, 100, 109, 
	121, 48, 57, 68, 89, 100, 121, 48, 
	57, 10, 10, 48, 49, 50, 51, 84, 
	116, 52, 57, 68, 77, 100, 109, 48, 
	57, 68, 77, 100, 109, 10, 84, 116, 
	50, 48, 49, 51, 53, 54, 57, 46, 
	72, 77, 83, 104, 109, 115, 48, 57, 
	48, 57, 83, 115, 48, 57, 83, 115, 
	48, 57, 83, 115, 10, 46, 72, 77, 
	83, 104, 109, 115, 10, 48, 53, 54, 
	57, 46, 77, 83, 109, 115, 48, 57, 
	46, 77, 83, 109, 115, 10, 48, 53, 
	54, 57, 46, 83, 115, 48, 57, 46, 
	83, 115, 46, 72, 77, 83, 104, 109, 
	115, 48, 51, 52, 57, 46, 72, 77, 
	83, 104, 109, 115, 48, 57, 10, 51, 
	84, 116, 48, 50, 52, 57, 68, 100, 
	48, 57, 68, 100, 68, 100, 48, 49, 
	68, 77, 100, 109, 48, 49, 50, 57, 
	68, 77, 100, 109, 48, 57, 68, 77, 
	100, 109, 48, 49, 10, 84, 116, 68, 
	77, 89, 100, 109, 121, 48, 49, 50, 
	57, 68, 89, 100, 121, 48, 57, 68, 
	77, 89, 100, 109, 121, 48, 57, 68, 
	77, 89, 100, 109, 121, 48, 49, 50, 
	57, 50, 48, 49, 51, 53, 54, 57, 
	46, 72, 77, 83, 104, 109, 115, 48, 
	57, 48, 57, 83, 115, 48, 57, 83, 
	115, 48, 57, 83, 115, 10, 46, 72, 
	77, 83, 104, 109, 115, 48, 57, 46, 
	72, 77, 83, 104, 109, 115, 48, 57, 
	48, 57, 83, 115, 48, 57, 83, 115, 
	48, 57, 83, 115, 10, 48, 53, 54, 
	57, 10, 48, 53, 54, 57, 46, 72, 
	77, 83, 104, 109, 115, 48, 51, 52, 
	57, 46, 72, 77, 83, 104, 109, 115, 
	48, 57, 46, 72, 77, 83, 104, 109, 
	115, 48, 57, 10, 48, 49, 50, 51, 
	84, 116, 52, 57, 48, 49, 50, 51, 
	84, 116, 52, 57, 48, 49, 50, 51, 
	84, 116, 52, 57, 50, 48, 49, 50, 
	48, 49, 0
};

static const char _date_machine_single_lengths[] = {
	0, 5, 3, 8, 1, 0, 4, 0, 
	0, 4, 0, 0, 5, 0, 3, 3, 
	3, 1, 1, 4, 1, 1, 4, 1, 
	1, 5, 1, 4, 4, 1, 4, 5, 
	9, 2, 0, 0, 0, 5, 4, 5, 
	7, 0, 4, 1, 4, 0, 1, 0, 
	1, 1, 1, 5, 4, 1, 0, 4, 
	3, 2, 0, 0, 0, 4, 6, 0, 
	0, 0, 1, 0, 2, 6, 1, 4, 
	1, 4, 1, 6, 1, 0, 3, 0, 
	3, 1, 4, 1, 4, 4, 4, 4, 
	4, 6, 5, 5, 5, 2, 4, 6, 
	1, 2, 5, 2, 8, 8, 4, 4, 
	4, 4, 4, 4, 8, 4, 4, 4, 
	4, 4, 1, 6, 5, 5, 5, 5, 
	11, 5, 5, 5, 8, 1, 2, 5, 
	2, 5, 6, 8, 10, 2, 5, 2, 
	4, 4, 1, 2, 5, 8, 6, 8, 
	4, 4, 4, 6, 5, 5, 1, 5, 
	2, 6, 8, 5, 5, 4, 1, 2, 
	1, 7, 6, 6, 4, 1, 7, 4, 
	4, 3, 1, 7, 0, 2, 2, 2, 
	1, 7, 1, 5, 5, 1, 3, 3, 
	7, 7, 4, 2, 2, 2, 4, 4, 
	4, 3, 6, 4, 6, 6, 1, 7, 
	0, 2, 2, 2, 1, 7, 7, 0, 
	2, 2, 2, 1, 1, 7, 7, 7, 
	7, 6, 6, 0, 1, 1
};

static const char _date_machine_range_lengths[] = {
	0, 1, 1, 1, 1, 1, 0, 1, 
	1, 0, 1, 1, 0, 1, 1, 1, 
	0, 0, 1, 0, 0, 0, 0, 0, 
	0, 0, 0, 0, 0, 1, 1, 2, 
	3, 1, 1, 1, 1, 3, 1, 1, 
	2, 2, 1, 2, 1, 1, 1, 1, 
	1, 1, 1, 1, 0, 1, 1, 2, 
	2, 1, 1, 1, 1, 3, 2, 2, 
	1, 1, 1, 1, 1, 2, 1, 2, 
	1, 2, 1, 3, 1, 1, 1, 1, 
	1, 1, 0, 0, 0, 2, 2, 2, 
	2, 2, 1, 2, 1, 1, 2, 3, 
	1, 2, 1, 1, 2, 2, 2, 2, 
	3, 2, 2, 3, 4, 2, 3, 2, 
	3, 3, 1, 2, 3, 2, 2, 2, 
	3, 1, 3, 1, 4, 1, 2, 3, 
	1, 2, 3, 3, 3, 1, 3, 1, 
	3, 3, 1, 2, 2, 4, 3, 4, 
	2, 3, 2, 2, 2, 2, 2, 2, 
	2, 1, 2, 1, 2, 2, 1, 2, 
	2, 1, 1, 1, 1, 0, 1, 1, 
	0, 0, 3, 1, 1, 1, 1, 0, 
	0, 0, 2, 1, 0, 2, 1, 0, 
	2, 1, 2, 1, 0, 1, 2, 1, 
	1, 0, 2, 1, 1, 2, 3, 1, 
	1, 1, 1, 0, 0, 1, 1, 1, 
	1, 1, 0, 2, 2, 2, 1, 1, 
	1, 1, 1, 0, 1, 1
};

static const short _date_machine_index_offsets[] = {
	0, 0, 7, 12, 22, 25, 27, 32, 
	34, 36, 41, 43, 45, 51, 53, 58, 
	63, 67, 69, 72, 77, 79, 81, 86, 
	88, 90, 96, 98, 103, 108, 111, 117, 
	125, 138, 142, 144, 146, 148, 157, 163, 
	170, 180, 183, 189, 193, 199, 201, 204, 
	206, 209, 212, 215, 222, 227, 230, 232, 
	239, 245, 249, 251, 253, 255, 263, 272, 
	275, 277, 279, 282, 284, 288, 297, 300, 
	307, 310, 317, 320, 330, 333, 335, 340, 
	342, 347, 350, 355, 357, 362, 369, 376, 
	383, 390, 399, 406, 414, 421, 425, 432, 
	442, 445, 450, 457, 461, 472, 483, 490, 
	497, 505, 512, 519, 527, 540, 547, 555, 
	562, 570, 578, 581, 590, 599, 607, 615, 
	623, 638, 645, 654, 661, 674, 677, 682, 
	691, 695, 703, 713, 725, 739, 743, 752, 
	756, 764, 772, 775, 780, 788, 801, 811, 
	824, 831, 839, 846, 855, 863, 871, 875, 
	883, 888, 896, 907, 914, 922, 929, 932, 
	937, 941, 950, 958, 966, 972, 974, 983, 
	989, 994, 998, 1003, 1012, 1014, 1018, 1022, 
	1025, 1027, 1035, 1039, 1046, 1052, 1056, 1061, 
	1065, 1075, 1084, 1091, 1095, 1098, 1102, 1109, 
	1115, 1121, 1125, 1134, 1140, 1148, 1157, 1162, 
	1171, 1173, 1177, 1181, 1184, 1186, 1195, 1204, 
	1206, 1210, 1214, 1217, 1221, 1225, 1235, 1244, 
	1253, 1262, 1270, 1278, 1279, 1282
};

static const unsigned char _date_machine_indicies[] = {
	0, 0, 2, 4, 5, 3, 1, 2, 
	6, 7, 3, 1, 9, 8, 10, 11, 
	12, 13, 8, 8, 8, 1, 15, 14, 
	1, 16, 1, 17, 18, 19, 19, 1, 
	20, 1, 21, 1, 17, 22, 19, 19, 
	1, 23, 1, 24, 1, 17, 25, 25, 
	19, 19, 1, 26, 1, 17, 19, 19, 
	27, 1, 17, 19, 19, 28, 1, 17, 
	19, 19, 1, 17, 1, 29, 16, 1, 
	17, 30, 19, 19, 1, 31, 1, 32, 
	1, 17, 33, 19, 19, 1, 34, 1, 
	35, 1, 17, 36, 36, 19, 19, 1, 
	37, 1, 17, 38, 19, 19, 1, 17, 
	28, 19, 19, 1, 39, 40, 1, 17, 
	18, 19, 19, 41, 1, 9, 8, 15, 
	8, 8, 8, 14, 1, 9, 8, 42, 
	44, 18, 8, 19, 8, 19, 8, 43, 
	41, 1, 45, 47, 46, 1, 48, 1, 
	48, 1, 48, 1, 9, 8, 50, 8, 
	8, 8, 49, 16, 1, 17, 18, 19, 
	19, 16, 1, 17, 29, 18, 19, 19, 
	16, 1, 9, 8, 50, 16, 29, 8, 
	8, 8, 49, 1, 40, 51, 1, 17, 
	18, 19, 19, 41, 1, 52, 51, 53, 
	1, 17, 30, 19, 19, 41, 1, 41, 
	1, 54, 53, 1, 41, 1, 55, 56, 
	1, 55, 57, 1, 55, 58, 1, 59, 
	60, 61, 62, 63, 64, 1, 65, 66, 
	67, 68, 1, 69, 70, 1, 71, 1, 
	9, 8, 15, 8, 8, 14, 1, 17, 
	72, 74, 73, 71, 1, 75, 77, 76, 
	1, 78, 1, 78, 1, 78, 1, 9, 
	8, 50, 8, 8, 49, 16, 1, 9, 
	8, 50, 16, 29, 8, 8, 49, 1, 
	70, 79, 1, 71, 1, 79, 1, 80, 
	79, 1, 71, 1, 55, 81, 82, 1, 
	17, 55, 83, 18, 19, 19, 84, 85, 
	1, 55, 86, 1, 17, 55, 19, 19, 
	87, 64, 1, 55, 88, 1, 17, 55, 
	19, 19, 25, 64, 1, 55, 64, 1, 
	90, 89, 55, 92, 89, 89, 89, 91, 
	86, 1, 94, 93, 1, 95, 1, 17, 
	19, 19, 96, 1, 97, 1, 17, 19, 
	19, 23, 1, 98, 95, 1, 17, 99, 
	19, 19, 1, 100, 1, 17, 34, 19, 
	19, 1, 17, 55, 19, 19, 101, 102, 
	1, 17, 55, 19, 19, 103, 88, 1, 
	17, 55, 19, 19, 25, 86, 1, 17, 
	55, 19, 19, 83, 64, 1, 17, 55, 
	104, 87, 19, 19, 101, 64, 1, 17, 
	55, 105, 19, 19, 88, 1, 17, 55, 
	106, 19, 19, 25, 64, 1, 17, 55, 
	107, 19, 19, 64, 1, 55, 108, 64, 
	1, 17, 55, 19, 19, 36, 64, 1, 
	90, 89, 55, 110, 89, 89, 89, 109, 
	64, 1, 55, 102, 1, 55, 111, 102, 
	64, 1, 17, 55, 112, 19, 19, 64, 
	1, 55, 106, 64, 1, 55, 113, 114, 
	115, 116, 18, 19, 19, 84, 85, 1, 
	90, 89, 55, 117, 118, 119, 89, 89, 
	89, 120, 1, 17, 55, 19, 19, 121, 
	102, 1, 17, 55, 19, 19, 122, 123, 
	1, 17, 55, 19, 19, 25, 124, 86, 
	1, 17, 55, 19, 19, 125, 88, 1, 
	17, 55, 19, 19, 25, 88, 1, 17, 
	55, 19, 19, 25, 87, 64, 1, 90, 
	89, 55, 127, 89, 19, 89, 19, 89, 
	126, 121, 102, 1, 17, 55, 19, 19, 
	128, 129, 1, 17, 55, 19, 19, 25, 
	130, 86, 1, 17, 55, 19, 19, 131, 
	123, 1, 17, 55, 19, 19, 25, 125, 
	88, 1, 17, 55, 19, 19, 25, 132, 
	64, 1, 55, 123, 1, 17, 55, 133, 
	122, 19, 19, 128, 123, 1, 17, 55, 
	134, 19, 19, 25, 124, 86, 1, 17, 
	55, 135, 19, 19, 125, 88, 1, 17, 
	55, 136, 19, 19, 25, 88, 1, 17, 
	55, 108, 19, 19, 25, 64, 1, 90, 
	89, 55, 127, 121, 137, 132, 89, 19, 
	89, 19, 89, 126, 64, 1, 17, 55, 
	138, 19, 19, 123, 1, 17, 55, 139, 
	19, 19, 25, 87, 64, 1, 17, 55, 
	136, 19, 19, 88, 1, 90, 89, 55, 
	141, 89, 19, 89, 19, 89, 140, 132, 
	64, 1, 55, 129, 1, 55, 142, 129, 
	123, 1, 17, 55, 143, 19, 19, 25, 
	87, 64, 1, 55, 144, 88, 1, 17, 
	55, 107, 19, 19, 25, 64, 1, 90, 
	89, 55, 119, 89, 89, 89, 118, 120, 
	1, 90, 89, 55, 119, 120, 145, 89, 
	89, 89, 118, 146, 1, 90, 89, 55, 
	147, 148, 149, 89, 19, 89, 19, 89, 
	87, 64, 1, 55, 150, 151, 1, 17, 
	55, 152, 19, 19, 25, 83, 64, 1, 
	55, 153, 86, 1, 17, 55, 19, 19, 
	36, 87, 64, 1, 17, 55, 19, 19, 
	25, 83, 64, 1, 55, 151, 1, 55, 
	154, 151, 88, 1, 17, 55, 112, 19, 
	19, 25, 64, 1, 90, 89, 55, 149, 
	89, 19, 89, 19, 89, 148, 87, 64, 
	1, 90, 89, 55, 92, 89, 89, 89, 
	155, 86, 1, 90, 89, 55, 157, 89, 
	19, 89, 19, 89, 156, 101, 102, 1, 
	17, 55, 19, 19, 158, 151, 1, 17, 
	55, 19, 19, 25, 159, 86, 1, 17, 
	55, 19, 19, 124, 86, 1, 17, 55, 
	160, 103, 19, 19, 158, 88, 1, 17, 
	55, 161, 19, 19, 25, 86, 1, 17, 
	55, 139, 19, 19, 87, 64, 1, 55, 
	82, 162, 1, 17, 55, 18, 19, 19, 
	84, 85, 1, 55, 163, 162, 164, 1, 
	17, 55, 165, 30, 19, 19, 85, 1, 
	90, 89, 55, 166, 109, 110, 89, 89, 
	89, 64, 1, 17, 55, 167, 19, 19, 
	102, 1, 17, 55, 168, 19, 19, 83, 
	64, 1, 17, 55, 19, 19, 36, 86, 
	1, 55, 85, 1, 55, 169, 164, 64, 
	1, 55, 85, 64, 1, 170, 171, 172, 
	173, 174, 176, 177, 175, 1, 179, 180, 
	181, 179, 180, 181, 178, 1, 179, 180, 
	181, 179, 180, 181, 182, 1, 183, 181, 
	183, 181, 182, 1, 184, 1, 170, 185, 
	186, 187, 188, 177, 177, 189, 1, 191, 
	180, 191, 180, 190, 1, 191, 180, 191, 
	180, 1, 170, 177, 177, 1, 193, 192, 
	194, 195, 1, 196, 198, 199, 200, 198, 
	199, 200, 197, 1, 201, 1, 200, 200, 
	202, 1, 200, 200, 203, 1, 200, 200, 
	1, 170, 1, 196, 198, 199, 200, 198, 
	199, 200, 1, 170, 204, 205, 1, 196, 
	199, 200, 199, 200, 206, 1, 196, 199, 
	200, 199, 200, 1, 170, 207, 208, 1, 
	196, 200, 200, 209, 1, 196, 200, 200, 
	1, 196, 198, 199, 200, 198, 199, 200, 
	197, 206, 1, 196, 198, 199, 200, 198, 
	199, 200, 206, 1, 170, 211, 177, 177, 
	210, 212, 1, 191, 191, 213, 1, 191, 
	191, 1, 191, 191, 213, 1, 191, 180, 
	191, 180, 190, 213, 1, 191, 180, 191, 
	180, 213, 1, 191, 180, 191, 180, 213, 
	1, 214, 177, 177, 1, 179, 180, 181, 
	179, 180, 181, 178, 215, 1, 179, 181, 
	179, 181, 182, 1, 179, 180, 181, 179, 
	180, 181, 215, 1, 179, 180, 181, 179, 
	180, 181, 215, 182, 1, 217, 216, 218, 
	219, 1, 220, 222, 223, 224, 222, 223, 
	224, 221, 1, 225, 1, 224, 224, 226, 
	1, 224, 224, 227, 1, 224, 224, 1, 
	214, 1, 220, 222, 223, 224, 222, 223, 
	224, 228, 1, 229, 230, 231, 232, 230, 
	231, 232, 228, 1, 233, 1, 232, 232, 
	234, 1, 232, 232, 235, 1, 232, 232, 
	1, 214, 204, 205, 1, 214, 207, 208, 
	1, 220, 222, 223, 224, 222, 223, 224, 
	221, 236, 1, 220, 230, 223, 224, 230, 
	223, 224, 228, 1, 220, 222, 223, 224, 
	222, 223, 224, 236, 1, 170, 171, 172, 
	173, 174, 177, 176, 175, 1, 171, 172, 
	173, 174, 176, 177, 175, 1, 171, 172, 
	173, 174, 177, 176, 175, 1, 1, 15, 
	14, 1, 94, 93, 1, 0
};

static const unsigned char _date_machine_trans_targs[] = {
	2, 0, 3, 48, 217, 218, 161, 216, 
	4, 220, 29, 41, 43, 46, 5, 18, 
	6, 219, 7, 17, 8, 9, 10, 11, 
	12, 13, 14, 15, 16, 19, 20, 21, 
	22, 23, 24, 25, 26, 27, 28, 30, 
	32, 31, 33, 37, 40, 34, 35, 36, 
	31, 38, 39, 42, 44, 45, 47, 3, 
	49, 50, 51, 52, 68, 150, 152, 159, 
	74, 53, 63, 65, 66, 54, 56, 55, 
	57, 61, 62, 58, 59, 60, 55, 64, 
	67, 69, 100, 70, 75, 95, 71, 72, 
	73, 76, 221, 85, 89, 77, 81, 78, 
	79, 80, 82, 83, 84, 86, 88, 87, 
	90, 91, 92, 93, 94, 96, 97, 98, 
	99, 101, 130, 131, 142, 102, 108, 120, 
	124, 103, 104, 107, 105, 106, 109, 115, 
	110, 113, 111, 112, 114, 116, 117, 118, 
	119, 121, 122, 123, 125, 126, 127, 128, 
	129, 132, 141, 133, 138, 139, 134, 137, 
	135, 136, 140, 143, 144, 147, 145, 146, 
	148, 149, 151, 153, 158, 154, 155, 156, 
	157, 160, 219, 162, 194, 196, 197, 163, 
	198, 170, 163, 193, 186, 166, 164, 165, 
	219, 167, 190, 191, 192, 168, 168, 169, 
	171, 184, 185, 177, 172, 177, 178, 181, 
	176, 173, 174, 175, 179, 180, 180, 182, 
	183, 183, 187, 189, 188, 188, 219, 195, 
	199, 213, 215, 205, 200, 205, 211, 212, 
	204, 201, 202, 203, 206, 207, 165, 165, 
	165, 208, 209, 210, 214
};

static const unsigned char _date_machine_trans_actions[] = {
	106, 0, 39, 1, 0, 0, 0, 0, 
	0, 3, 1, 1, 1, 1, 1, 1, 
	17, 3, 0, 25, 1, 19, 0, 1, 
	21, 0, 54, 23, 23, 17, 0, 1, 
	19, 0, 1, 21, 0, 54, 23, 17, 
	60, 15, 0, 66, 66, 1, 1, 1, 
	13, 45, 45, 17, 17, 0, 0, 9, 
	0, 0, 9, 0, 1, 1, 1, 1, 
	0, 1, 1, 1, 1, 0, 11, 15, 
	0, 66, 66, 1, 1, 1, 13, 0, 
	0, 17, 60, 1, 66, 15, 19, 1, 
	21, 0, 3, 48, 48, 1, 1, 17, 
	1, 19, 17, 1, 19, 69, 17, 51, 
	45, 81, 19, 1, 21, 1, 1, 17, 
	1, 42, 42, 42, 42, 90, 151, 151, 
	114, 69, 94, 78, 75, 51, 45, 45, 
	156, 126, 48, 134, 1, 146, 75, 102, 
	81, 45, 138, 48, 1, 1, 142, 1, 
	87, 118, 63, 1, 1, 1, 130, 72, 
	1, 78, 84, 110, 45, 45, 122, 48, 
	98, 75, 17, 17, 0, 66, 48, 69, 
	51, 0, 5, 1, 1, 1, 1, 1, 
	0, 0, 0, 31, 29, 27, 0, 31, 
	7, 1, 1, 1, 1, 1, 0, 31, 
	1, 1, 1, 1, 0, 0, 33, 35, 
	37, 0, 0, 0, 1, 1, 0, 1, 
	1, 0, 1, 1, 1, 0, 57, 0, 
	1, 1, 1, 1, 0, 0, 33, 35, 
	37, 0, 0, 0, 0, 0, 33, 35, 
	37, 0, 0, 0, 0
};

static const int date_machine_start = 1;
static const int date_machine_first_final = 219;
static const int date_machine_error = 0;

static const int date_machine_en_main = 1;


#line 40 "mtime_iso8601.rl"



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
    int 	    ms;
    char	    timeZoneOffSet;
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

    
#line 633 "mtime_iso8601.c"
	{
	cs = date_machine_start;
	}

#line 638 "mtime_iso8601.c"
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
#line 71 "mtime_iso8601.rl"
	{
	    ts = p;
	  }
	break;
	case 1:
#line 76 "mtime_iso8601.rl"
	{
	    *stat = DATETIME_MATCH;
	  }
	break;
	case 2:
#line 81 "mtime_iso8601.rl"
	{
	    *stat = DURATION_MATCH_STD;
	  }
	break;
	case 3:
#line 86 "mtime_iso8601.rl"
	{
            *stat = DURATION_MATCH_LONG;
          }
	break;
	case 4:
#line 91 "mtime_iso8601.rl"
	{
	    dtObj->sign_of_year = (*p);
	  }
	break;
	case 5:
#line 96 "mtime_iso8601.rl"
	{
	    duObj->sign = (*p);
	  }
	break;
	case 6:
#line 101 "mtime_iso8601.rl"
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
#line 126 "mtime_iso8601.rl"
	{
	    te = p+1;
	    char _month[MAX_BUFFER_LENGTH] = {0};
	    strncpy( _month, ts, (size_t)(te-ts));
	    _month[MAX_BUFFER_LENGTH-1] = '\0';
	    dtObj->month = atoi(_month);
	  }
	break;
	case 8:
#line 135 "mtime_iso8601.rl"
	{
	    te = p+1;
	    char _day[MAX_BUFFER_LENGTH] = {0};
	    strncpy( _day, ts, (size_t)(te-ts));
	    _day[MAX_BUFFER_LENGTH-1] = '\0';
	    dtObj->day = atoi(_day);
	    dtObj->flag_365type_day = 0;
	  }
	break;
	case 9:
#line 145 "mtime_iso8601.rl"
	{
	    te = p+1;
	    char _day[MAX_BUFFER_LENGTH] = {0};
	    strncpy( _day, ts, (size_t)(te-ts));
	    _day[MAX_BUFFER_LENGTH-1] = '\0';
	    dtObj->day = atoi(_day);
	    dtObj->flag_365type_day = 1;
	  }
	break;
	case 10:
#line 155 "mtime_iso8601.rl"
	{
	    te = p+1;
	    char _hour[MAX_BUFFER_LENGTH] = {0};
	    strncpy( _hour, ts, (size_t)(te-ts));
	    _hour[MAX_BUFFER_LENGTH-1] = '\0';
	    dtObj->hour = atoi(_hour);
	  }
	break;
	case 11:
#line 164 "mtime_iso8601.rl"
	{
	    te = p+1;
	    char _minute[MAX_BUFFER_LENGTH] = {0};
	    strncpy( _minute, ts, (size_t)(te-ts));
	    _minute[MAX_BUFFER_LENGTH-1] = '\0';
	    dtObj->minute = atoi(_minute);
	  }
	break;
	case 12:
#line 173 "mtime_iso8601.rl"
	{
	    te = p+1;
	    char _second[MAX_BUFFER_LENGTH] = {0};
	    strncpy( _second, ts, (size_t)(te-ts));
	    _second[MAX_BUFFER_LENGTH-1] = '\0';
	    dtObj->second = atoi(_second);                
	  }
	break;
	case 13:
#line 182 "mtime_iso8601.rl"
	{
	    te = p+1;
	    char _ms[8] = {0};
	    strncpy( _ms, ts, (size_t)(te-ts));
	    _ms[8-1] = '\0';
	    dtObj->ms = atoi(_ms);
	  }
	break;
	case 14:
#line 191 "mtime_iso8601.rl"
	{
	    dtObj->timeZoneOffSet = (*p);
	  }
	break;
	case 15:
#line 196 "mtime_iso8601.rl"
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
	case 16:
#line 211 "mtime_iso8601.rl"
	{
	    te = p;
	    char _du_month[MAX_BUFFER_LENGTH] = {0};
	    strncpy( _du_month, ts, (size_t)(te-ts));
	    _du_month[MAX_BUFFER_LENGTH-1] = '\0';
	    duObj->month = atoi(_du_month);
	  }
	break;
	case 17:
#line 220 "mtime_iso8601.rl"
	{
	    te = p;
	    char _du_day[MAX_BUFFER_LENGTH] = {0};
	    strncpy( _du_day, ts, (size_t)(te-ts));
	    _du_day[MAX_BUFFER_LENGTH-1] = '\0';
	    duObj->day = atoi(_du_day);     
	  }
	break;
	case 18:
#line 229 "mtime_iso8601.rl"
	{
	    te = p;
	    char _du_hour[MAX_BUFFER_LENGTH] = {0};
	    strncpy( _du_hour, ts, (size_t)(te-ts));
	    _du_hour[MAX_BUFFER_LENGTH-1] = '\0';
	    duObj->hour = atoi(_du_hour);
	  }
	break;
	case 19:
#line 238 "mtime_iso8601.rl"
	{
	    te = p;
	    char _du_minute[MAX_BUFFER_LENGTH] = {0};
	    strncpy( _du_minute, ts, (size_t)(te-ts));
	    _du_minute[MAX_BUFFER_LENGTH-1] = '\0';
	    duObj->minute = atoi(_du_minute);
	  }
	break;
	case 20:
#line 247 "mtime_iso8601.rl"
	{
	    te = p;
	    char _du_second[MAX_BUFFER_LENGTH] = {0};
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
#line 938 "mtime_iso8601.c"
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

#line 584 "mtime_iso8601.rl"

    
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
	datetimeObj->day 	= dtObj.day;               
	datetimeObj->hour 	= dtObj.hour;
	datetimeObj->minute 	= dtObj.minute;
	datetimeObj->second 	= dtObj.second;
	datetimeObj->ms 	= dtObj.ms;
	datetimeObj->timeZoneOffSet = dtObj.timeZoneOffSet;
      }               
    else if((stat == DURATION_MATCH_STD || stat == DURATION_MATCH_LONG) && (RAISE_YEAR_OUT_OF_BOUND_EXCEPTION == false))
      {
       if (stat == DURATION_MATCH_STD)     
         durationObj->flag_std_form = true;
       else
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
    struct iso8601_datetime* dummy_isoDtObj = new_iso8601_datetime('+',0,0,0,0,0,0,0,'Z');
    if ( dummy_isoDtObj == NULL)
      return FAILURE;

    stat = get_date_time(test_string, dummy_isoDtObj, dummy_isoDObj);

    deallocate_iso8601_datetime(dummy_isoDtObj);

    return stat;
  }


struct iso8601_datetime* 
new_iso8601_datetime( char _sign_of_year, int64_t _year, int _month, int _day, int _hour, int _minute, int _second, int _ms, char _timeZoneOffSet )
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
    isoDtObj->timeZoneOffSet 	= _timeZoneOffSet;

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
