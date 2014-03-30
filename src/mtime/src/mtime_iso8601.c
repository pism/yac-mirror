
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
	0, 0, 6, 10, 19, 22, 24, 28, 
	30, 32, 36, 38, 40, 45, 47, 52, 
	57, 60, 61, 64, 68, 69, 70, 74, 
	75, 76, 81, 82, 86, 90, 93, 99, 
	107, 121, 125, 127, 129, 131, 141, 147, 
	154, 164, 168, 174, 179, 185, 187, 190, 
	192, 195, 198, 201, 208, 212, 215, 217, 
	224, 228, 230, 234, 244, 247, 255, 258, 
	266, 269, 280, 283, 285, 290, 292, 297, 
	300, 304, 305, 309, 317, 325, 333, 341, 
	351, 358, 367, 374, 378, 386, 397, 400, 
	406, 413, 417, 429, 440, 448, 456, 466, 
	474, 482, 492, 507, 515, 525, 533, 543, 
	553, 556, 566, 577, 586, 595, 604, 620, 
	627, 638, 645, 660, 663, 669, 680, 684, 
	693, 704, 717, 732, 736, 747, 751, 761, 
	771, 774, 780, 789, 804, 815, 830, 838, 
	848, 856, 866, 875, 884, 889, 898, 904, 
	912, 923, 930, 939, 947, 950, 956, 961, 
	969, 974, 979, 983, 984, 992, 996, 998, 
	1000, 1007, 1013, 1015, 1018, 1021, 1022, 1023, 
	1027, 1032, 1037, 1040, 1045, 1049, 1051, 1059, 
	1065, 1072, 1075, 1076, 1079, 1085, 1089, 1093, 
	1095, 1102, 1106, 1111, 1118, 1125, 1131, 1133, 
	1136, 1139, 1140, 1141, 1147, 1153, 1155, 1158, 
	1161, 1162, 1167, 1172, 1180, 1186, 1192, 1199, 
	1199, 1202
};

static const char _date_machine_trans_keys[] = {
	36, 43, 45, 80, 48, 57, 45, 80, 
	48, 57, 10, 32, 48, 49, 50, 51, 
	84, 9, 13, 50, 48, 49, 48, 57, 
	10, 58, 90, 122, 48, 53, 48, 57, 
	10, 58, 90, 122, 48, 53, 48, 57, 
	10, 44, 46, 90, 122, 48, 57, 10, 
	90, 122, 48, 57, 10, 90, 122, 48, 
	57, 10, 90, 122, 10, 52, 48, 51, 
	10, 58, 90, 122, 48, 48, 10, 58, 
	90, 122, 48, 48, 10, 44, 46, 90, 
	122, 48, 10, 48, 90, 122, 10, 48, 
	90, 122, 48, 49, 57, 10, 58, 90, 
	122, 49, 57, 10, 32, 50, 84, 9, 
	13, 48, 49, 10, 32, 45, 50, 58, 
	84, 90, 122, 9, 13, 48, 49, 51, 
	57, 48, 51, 49, 50, 49, 57, 48, 
	57, 48, 49, 10, 32, 50, 84, 9, 
	13, 48, 49, 51, 57, 10, 58, 90, 
	122, 48, 57, 10, 52, 58, 90, 122, 
	48, 51, 10, 32, 50, 51, 52, 84, 
	9, 13, 48, 49, 48, 50, 51, 57, 
	10, 58, 90, 122, 48, 57, 52, 48, 
	51, 53, 57, 10, 58, 90, 122, 48, 
	57, 48, 57, 54, 48, 53, 48, 54, 
	45, 48, 57, 45, 48, 57, 45, 48, 
	57, 45, 48, 49, 50, 51, 52, 57, 
	48, 49, 50, 51, 48, 49, 57, 49, 
	57, 10, 45, 50, 48, 49, 51, 57, 
	48, 50, 51, 57, 48, 57, 45, 48, 
	49, 57, 10, 45, 48, 58, 90, 122, 
	49, 53, 54, 57, 45, 48, 57, 10, 
	45, 90, 122, 48, 53, 54, 57, 45, 
	48, 57, 10, 45, 90, 122, 44, 46, 
	48, 57, 45, 48, 57, 10, 32, 45, 
	50, 84, 9, 13, 48, 49, 51, 57, 
	50, 48, 49, 48, 57, 10, 90, 122, 
	48, 53, 48, 57, 10, 90, 122, 48, 
	53, 52, 48, 51, 10, 48, 90, 122, 
	48, 10, 48, 90, 122, 10, 45, 90, 
	122, 48, 53, 54, 57, 10, 45, 90, 
	122, 48, 53, 54, 57, 10, 45, 90, 
	122, 44, 46, 48, 57, 10, 45, 90, 
	122, 48, 53, 54, 57, 10, 45, 52, 
	53, 90, 122, 48, 51, 54, 57, 10, 
	45, 48, 90, 122, 49, 57, 10, 45, 
	48, 90, 122, 44, 46, 49, 57, 10, 
	45, 48, 90, 122, 49, 57, 45, 48, 
	49, 57, 10, 45, 90, 122, 44, 46, 
	48, 57, 10, 32, 45, 50, 84, 9, 
	13, 48, 49, 51, 57, 45, 48, 57, 
	45, 52, 48, 51, 53, 57, 10, 45, 
	48, 90, 122, 49, 57, 45, 48, 49, 
	57, 45, 48, 49, 50, 51, 58, 90, 
	122, 52, 53, 54, 57, 10, 32, 45, 
	48, 49, 50, 84, 9, 13, 51, 57, 
	10, 45, 90, 122, 48, 53, 54, 57, 
	10, 45, 90, 122, 48, 53, 54, 57, 
	10, 45, 90, 122, 44, 46, 48, 53, 
	54, 57, 10, 45, 90, 122, 48, 53, 
	54, 57, 10, 45, 90, 122, 44, 46, 
	48, 57, 10, 45, 90, 122, 44, 46, 
	48, 53, 54, 57, 10, 32, 45, 50, 
	84, 90, 122, 9, 13, 48, 49, 51, 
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
	51, 52, 53, 84, 90, 122, 9, 13, 
	48, 49, 54, 57, 10, 45, 48, 90, 
	122, 49, 57, 10, 45, 48, 90, 122, 
	44, 46, 49, 53, 54, 57, 10, 45, 
	48, 90, 122, 49, 57, 10, 32, 45, 
	50, 84, 90, 122, 9, 13, 48, 49, 
	51, 53, 54, 57, 45, 48, 57, 45, 
	52, 48, 51, 53, 57, 10, 45, 48, 
	90, 122, 44, 46, 49, 53, 54, 57, 
	45, 48, 49, 57, 10, 45, 48, 90, 
	122, 44, 46, 49, 57, 10, 32, 45, 
	50, 84, 9, 13, 48, 49, 51, 57, 
	10, 32, 45, 50, 51, 52, 84, 9, 
	13, 48, 49, 53, 57, 10, 32, 45, 
	48, 49, 50, 84, 90, 122, 9, 13, 
	51, 53, 54, 57, 45, 48, 49, 57, 
	10, 45, 48, 90, 122, 44, 46, 49, 
	53, 54, 57, 45, 48, 49, 57, 10, 
	45, 90, 122, 44, 46, 48, 53, 54, 
	57, 10, 45, 90, 122, 44, 46, 48, 
	53, 54, 57, 45, 48, 57, 45, 52, 
	48, 51, 53, 57, 10, 45, 48, 90, 
	122, 44, 46, 49, 57, 10, 32, 45, 
	50, 84, 90, 122, 9, 13, 48, 49, 
	51, 53, 54, 57, 10, 32, 45, 50, 
	84, 9, 13, 48, 49, 51, 57, 10, 
	32, 45, 50, 84, 90, 122, 9, 13, 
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
	10, 32, 45, 48, 49, 50, 84, 9, 
	13, 51, 57, 10, 45, 48, 90, 122, 
	49, 57, 10, 45, 48, 90, 122, 49, 
	53, 54, 57, 10, 45, 90, 122, 44, 
	46, 48, 57, 45, 48, 57, 45, 54, 
	48, 53, 55, 57, 45, 48, 54, 55, 
	57, 10, 48, 49, 50, 51, 84, 52, 
	57, 68, 77, 89, 48, 57, 68, 77, 
	89, 48, 57, 68, 89, 48, 57, 10, 
	10, 48, 49, 50, 51, 84, 52, 57, 
	68, 77, 48, 57, 68, 77, 10, 84, 
	50, 48, 49, 51, 53, 54, 57, 46, 
	72, 77, 83, 48, 57, 48, 57, 83, 
	48, 57, 83, 48, 57, 83, 10, 46, 
	72, 77, 83, 10, 48, 53, 54, 57, 
	46, 77, 83, 48, 57, 46, 77, 83, 
	10, 48, 53, 54, 57, 46, 83, 48, 
	57, 46, 83, 46, 72, 77, 83, 48, 
	51, 52, 57, 46, 72, 77, 83, 48, 
	57, 10, 51, 84, 48, 50, 52, 57, 
	68, 48, 57, 68, 68, 48, 49, 68, 
	77, 48, 49, 50, 57, 68, 77, 48, 
	57, 68, 77, 48, 49, 10, 84, 68, 
	77, 89, 48, 49, 50, 57, 68, 89, 
	48, 57, 68, 77, 89, 48, 57, 68, 
	77, 89, 48, 49, 50, 57, 50, 48, 
	49, 51, 53, 54, 57, 46, 72, 77, 
	83, 48, 57, 48, 57, 83, 48, 57, 
	83, 48, 57, 83, 10, 46, 72, 77, 
	83, 48, 57, 46, 72, 77, 83, 48, 
	57, 48, 57, 83, 48, 57, 83, 48, 
	57, 83, 10, 48, 53, 54, 57, 10, 
	48, 53, 54, 57, 46, 72, 77, 83, 
	48, 51, 52, 57, 46, 72, 77, 83, 
	48, 57, 46, 72, 77, 83, 48, 57, 
	48, 49, 50, 51, 84, 52, 57, 50, 
	48, 49, 50, 48, 49, 0
};

static const char _date_machine_single_lengths[] = {
	0, 4, 2, 7, 1, 0, 4, 0, 
	0, 4, 0, 0, 5, 0, 3, 3, 
	3, 1, 1, 4, 1, 1, 4, 1, 
	1, 5, 1, 4, 4, 1, 4, 4, 
	8, 2, 0, 0, 0, 4, 4, 5, 
	6, 0, 4, 1, 4, 0, 1, 0, 
	1, 1, 1, 5, 4, 1, 0, 3, 
	0, 0, 2, 6, 1, 4, 1, 4, 
	1, 5, 1, 0, 3, 0, 3, 1, 
	4, 1, 4, 4, 4, 4, 4, 6, 
	5, 5, 5, 2, 4, 5, 1, 2, 
	5, 2, 8, 7, 4, 4, 4, 4, 
	4, 4, 7, 4, 4, 4, 4, 4, 
	1, 6, 5, 5, 5, 5, 10, 5, 
	5, 5, 7, 1, 2, 5, 2, 5, 
	5, 7, 9, 2, 5, 2, 4, 4, 
	1, 2, 5, 7, 5, 7, 4, 4, 
	4, 6, 5, 5, 1, 5, 2, 6, 
	7, 5, 5, 4, 1, 2, 1, 6, 
	3, 3, 2, 1, 6, 2, 2, 2, 
	1, 4, 0, 1, 1, 1, 1, 4, 
	1, 3, 3, 1, 2, 2, 4, 4, 
	3, 1, 1, 1, 2, 2, 2, 2, 
	3, 2, 3, 3, 1, 4, 0, 1, 
	1, 1, 1, 4, 4, 0, 1, 1, 
	1, 1, 1, 4, 4, 4, 5, 0, 
	1, 1
};

static const char _date_machine_range_lengths[] = {
	0, 1, 1, 1, 1, 1, 0, 1, 
	1, 0, 1, 1, 0, 1, 1, 1, 
	0, 0, 1, 0, 0, 0, 0, 0, 
	0, 0, 0, 0, 0, 1, 1, 2, 
	3, 1, 1, 1, 1, 3, 1, 1, 
	2, 2, 1, 2, 1, 1, 1, 1, 
	1, 1, 1, 1, 0, 1, 1, 2, 
	2, 1, 1, 2, 1, 2, 1, 2, 
	1, 3, 1, 1, 1, 1, 1, 1, 
	0, 0, 0, 2, 2, 2, 2, 2, 
	1, 2, 1, 1, 2, 3, 1, 2, 
	1, 1, 2, 2, 2, 2, 3, 2, 
	2, 3, 4, 2, 3, 2, 3, 3, 
	1, 2, 3, 2, 2, 2, 3, 1, 
	3, 1, 4, 1, 2, 3, 1, 2, 
	3, 3, 3, 1, 3, 1, 3, 3, 
	1, 2, 2, 4, 3, 4, 2, 3, 
	2, 2, 2, 2, 2, 2, 2, 1, 
	2, 1, 2, 2, 1, 2, 2, 1, 
	1, 1, 1, 0, 1, 1, 0, 0, 
	3, 1, 1, 1, 1, 0, 0, 0, 
	2, 1, 0, 2, 1, 0, 2, 1, 
	2, 1, 0, 1, 2, 1, 1, 0, 
	2, 1, 1, 2, 3, 1, 1, 1, 
	1, 0, 0, 1, 1, 1, 1, 1, 
	0, 2, 2, 2, 1, 1, 1, 0, 
	1, 1
};

static const short _date_machine_index_offsets[] = {
	0, 0, 6, 10, 19, 22, 24, 29, 
	31, 33, 38, 40, 42, 48, 50, 55, 
	60, 64, 66, 69, 74, 76, 78, 83, 
	85, 87, 93, 95, 100, 105, 108, 114, 
	121, 133, 137, 139, 141, 143, 151, 157, 
	164, 173, 176, 182, 186, 192, 194, 197, 
	199, 202, 205, 208, 215, 220, 223, 225, 
	231, 234, 236, 240, 249, 252, 259, 262, 
	269, 272, 281, 284, 286, 291, 293, 298, 
	301, 306, 308, 313, 320, 327, 334, 341, 
	350, 357, 365, 372, 376, 383, 392, 395, 
	400, 407, 411, 422, 432, 439, 446, 454, 
	461, 468, 476, 488, 495, 503, 510, 518, 
	526, 529, 538, 547, 555, 563, 571, 585, 
	592, 601, 608, 620, 623, 628, 637, 641, 
	649, 658, 669, 682, 686, 695, 699, 707, 
	715, 718, 723, 731, 743, 752, 764, 771, 
	779, 786, 795, 803, 811, 815, 823, 828, 
	836, 846, 853, 861, 868, 871, 876, 880, 
	888, 893, 898, 902, 904, 912, 916, 919, 
	922, 927, 933, 935, 938, 941, 943, 945, 
	950, 954, 959, 963, 967, 971, 974, 981, 
	987, 993, 996, 998, 1001, 1006, 1010, 1014, 
	1017, 1023, 1027, 1032, 1038, 1043, 1049, 1051, 
	1054, 1057, 1059, 1061, 1067, 1073, 1075, 1078, 
	1081, 1083, 1087, 1091, 1098, 1104, 1110, 1117, 
	1118, 1121
};

static const unsigned char _date_machine_indicies[] = {
	0, 0, 2, 4, 3, 1, 2, 5, 
	3, 1, 7, 6, 8, 9, 10, 11, 
	6, 6, 1, 13, 12, 1, 14, 1, 
	15, 16, 17, 17, 1, 18, 1, 19, 
	1, 15, 20, 17, 17, 1, 21, 1, 
	22, 1, 15, 23, 23, 17, 17, 1, 
	24, 1, 15, 17, 17, 25, 1, 15, 
	17, 17, 26, 1, 15, 17, 17, 1, 
	15, 1, 27, 14, 1, 15, 28, 17, 
	17, 1, 29, 1, 30, 1, 15, 31, 
	17, 17, 1, 32, 1, 33, 1, 15, 
	34, 34, 17, 17, 1, 35, 1, 15, 
	36, 17, 17, 1, 15, 26, 17, 17, 
	1, 37, 38, 1, 15, 16, 17, 17, 
	39, 1, 7, 6, 13, 6, 6, 12, 
	1, 7, 6, 40, 42, 16, 6, 17, 
	17, 6, 41, 39, 1, 43, 45, 44, 
	1, 46, 1, 46, 1, 46, 1, 7, 
	6, 48, 6, 6, 47, 14, 1, 15, 
	16, 17, 17, 14, 1, 15, 27, 16, 
	17, 17, 14, 1, 7, 6, 48, 14, 
	27, 6, 6, 47, 1, 38, 49, 1, 
	15, 16, 17, 17, 39, 1, 50, 49, 
	51, 1, 15, 28, 17, 17, 39, 1, 
	39, 1, 52, 51, 1, 39, 1, 53, 
	54, 1, 53, 55, 1, 53, 56, 1, 
	57, 58, 59, 60, 61, 62, 1, 63, 
	64, 65, 11, 1, 66, 67, 1, 39, 
	1, 15, 40, 42, 41, 39, 1, 67, 
	51, 1, 51, 1, 53, 68, 69, 1, 
	15, 53, 70, 16, 17, 17, 71, 72, 
	1, 53, 73, 1, 15, 53, 17, 17, 
	74, 62, 1, 53, 75, 1, 15, 53, 
	17, 17, 23, 62, 1, 53, 62, 1, 
	77, 76, 53, 79, 76, 76, 78, 73, 
	1, 81, 80, 1, 82, 1, 15, 17, 
	17, 83, 1, 84, 1, 15, 17, 17, 
	21, 1, 85, 82, 1, 15, 86, 17, 
	17, 1, 87, 1, 15, 32, 17, 17, 
	1, 15, 53, 17, 17, 88, 89, 1, 
	15, 53, 17, 17, 90, 75, 1, 15, 
	53, 17, 17, 23, 73, 1, 15, 53, 
	17, 17, 70, 62, 1, 15, 53, 91, 
	74, 17, 17, 88, 62, 1, 15, 53, 
	92, 17, 17, 75, 1, 15, 53, 93, 
	17, 17, 23, 62, 1, 15, 53, 94, 
	17, 17, 62, 1, 53, 95, 62, 1, 
	15, 53, 17, 17, 34, 62, 1, 77, 
	76, 53, 97, 76, 76, 96, 62, 1, 
	53, 89, 1, 53, 98, 89, 62, 1, 
	15, 53, 99, 17, 17, 62, 1, 53, 
	93, 62, 1, 53, 100, 101, 102, 103, 
	16, 17, 17, 71, 72, 1, 77, 76, 
	53, 104, 105, 106, 76, 76, 107, 1, 
	15, 53, 17, 17, 108, 89, 1, 15, 
	53, 17, 17, 109, 110, 1, 15, 53, 
	17, 17, 23, 111, 73, 1, 15, 53, 
	17, 17, 112, 75, 1, 15, 53, 17, 
	17, 23, 75, 1, 15, 53, 17, 17, 
	23, 74, 62, 1, 77, 76, 53, 114, 
	76, 17, 17, 76, 113, 108, 89, 1, 
	15, 53, 17, 17, 115, 116, 1, 15, 
	53, 17, 17, 23, 117, 73, 1, 15, 
	53, 17, 17, 118, 110, 1, 15, 53, 
	17, 17, 23, 112, 75, 1, 15, 53, 
	17, 17, 23, 119, 62, 1, 53, 110, 
	1, 15, 53, 120, 109, 17, 17, 115, 
	110, 1, 15, 53, 121, 17, 17, 23, 
	111, 73, 1, 15, 53, 122, 17, 17, 
	112, 75, 1, 15, 53, 123, 17, 17, 
	23, 75, 1, 15, 53, 95, 17, 17, 
	23, 62, 1, 77, 76, 53, 114, 108, 
	124, 119, 76, 17, 17, 76, 113, 62, 
	1, 15, 53, 125, 17, 17, 110, 1, 
	15, 53, 126, 17, 17, 23, 74, 62, 
	1, 15, 53, 123, 17, 17, 75, 1, 
	77, 76, 53, 128, 76, 17, 17, 76, 
	127, 119, 62, 1, 53, 116, 1, 53, 
	129, 116, 110, 1, 15, 53, 130, 17, 
	17, 23, 74, 62, 1, 53, 131, 75, 
	1, 15, 53, 94, 17, 17, 23, 62, 
	1, 77, 76, 53, 106, 76, 76, 105, 
	107, 1, 77, 76, 53, 106, 107, 132, 
	76, 76, 105, 133, 1, 77, 76, 53, 
	134, 135, 136, 76, 17, 17, 76, 74, 
	62, 1, 53, 137, 138, 1, 15, 53, 
	139, 17, 17, 23, 70, 62, 1, 53, 
	140, 73, 1, 15, 53, 17, 17, 34, 
	74, 62, 1, 15, 53, 17, 17, 23, 
	70, 62, 1, 53, 138, 1, 53, 141, 
	138, 75, 1, 15, 53, 99, 17, 17, 
	23, 62, 1, 77, 76, 53, 136, 76, 
	17, 17, 76, 135, 74, 62, 1, 77, 
	76, 53, 79, 76, 76, 142, 73, 1, 
	77, 76, 53, 144, 76, 17, 17, 76, 
	143, 88, 89, 1, 15, 53, 17, 17, 
	145, 138, 1, 15, 53, 17, 17, 23, 
	146, 73, 1, 15, 53, 17, 17, 111, 
	73, 1, 15, 53, 147, 90, 17, 17, 
	145, 75, 1, 15, 53, 148, 17, 17, 
	23, 73, 1, 15, 53, 126, 17, 17, 
	74, 62, 1, 53, 69, 149, 1, 15, 
	53, 16, 17, 17, 71, 72, 1, 53, 
	150, 149, 151, 1, 15, 53, 152, 28, 
	17, 17, 72, 1, 77, 76, 53, 153, 
	96, 97, 76, 76, 62, 1, 15, 53, 
	154, 17, 17, 89, 1, 15, 53, 155, 
	17, 17, 70, 62, 1, 15, 53, 17, 
	17, 34, 73, 1, 53, 72, 1, 53, 
	156, 151, 62, 1, 53, 72, 62, 1, 
	157, 158, 159, 160, 161, 163, 162, 1, 
	165, 166, 167, 164, 1, 165, 166, 167, 
	168, 1, 169, 167, 168, 1, 170, 1, 
	157, 171, 172, 173, 174, 176, 175, 1, 
	178, 166, 177, 1, 178, 166, 1, 157, 
	176, 1, 180, 179, 181, 182, 1, 183, 
	185, 186, 187, 184, 1, 188, 1, 187, 
	189, 1, 187, 190, 1, 187, 1, 157, 
	1, 183, 185, 186, 187, 1, 157, 191, 
	192, 1, 183, 186, 187, 193, 1, 183, 
	186, 187, 1, 157, 194, 195, 1, 183, 
	187, 196, 1, 183, 187, 1, 183, 185, 
	186, 187, 184, 193, 1, 183, 185, 186, 
	187, 193, 1, 157, 198, 176, 197, 199, 
	1, 178, 200, 1, 178, 1, 178, 200, 
	1, 178, 166, 177, 200, 1, 178, 166, 
	200, 1, 178, 166, 200, 1, 201, 176, 
	1, 165, 166, 167, 164, 202, 1, 165, 
	167, 168, 1, 165, 166, 167, 202, 1, 
	165, 166, 167, 202, 168, 1, 204, 203, 
	205, 206, 1, 207, 209, 210, 211, 208, 
	1, 212, 1, 211, 213, 1, 211, 214, 
	1, 211, 1, 201, 1, 207, 209, 210, 
	211, 215, 1, 216, 217, 218, 219, 215, 
	1, 220, 1, 219, 221, 1, 219, 222, 
	1, 219, 1, 201, 191, 192, 1, 201, 
	194, 195, 1, 207, 209, 210, 211, 208, 
	223, 1, 207, 217, 210, 211, 215, 1, 
	207, 209, 210, 211, 223, 1, 158, 159, 
	160, 161, 163, 162, 1, 1, 13, 12, 
	1, 81, 80, 1, 0
};

static const unsigned char _date_machine_trans_targs[] = {
	2, 0, 3, 48, 206, 151, 4, 208, 
	29, 41, 43, 46, 5, 18, 6, 207, 
	7, 17, 8, 9, 10, 11, 12, 13, 
	14, 15, 16, 19, 20, 21, 22, 23, 
	24, 25, 26, 27, 28, 30, 32, 31, 
	33, 37, 40, 34, 35, 36, 31, 38, 
	39, 42, 44, 45, 47, 3, 49, 50, 
	51, 52, 58, 140, 142, 149, 64, 53, 
	56, 57, 54, 55, 59, 90, 60, 65, 
	85, 61, 62, 63, 66, 209, 75, 79, 
	67, 71, 68, 69, 70, 72, 73, 74, 
	76, 78, 77, 80, 81, 82, 83, 84, 
	86, 87, 88, 89, 91, 120, 121, 132, 
	92, 98, 110, 114, 93, 94, 97, 95, 
	96, 99, 105, 100, 103, 101, 102, 104, 
	106, 107, 108, 109, 111, 112, 113, 115, 
	116, 117, 118, 119, 122, 131, 123, 128, 
	129, 124, 127, 125, 126, 130, 133, 134, 
	137, 135, 136, 138, 139, 141, 143, 148, 
	144, 145, 146, 147, 150, 207, 152, 184, 
	186, 187, 153, 188, 153, 183, 176, 156, 
	154, 155, 207, 157, 180, 181, 182, 158, 
	160, 158, 159, 161, 174, 175, 167, 162, 
	167, 168, 171, 166, 163, 164, 165, 169, 
	170, 170, 172, 173, 173, 177, 179, 178, 
	178, 207, 185, 189, 203, 205, 195, 190, 
	195, 201, 202, 194, 191, 192, 193, 196, 
	197, 155, 155, 155, 198, 199, 200, 204
};

static const unsigned char _date_machine_trans_actions[] = {
	106, 0, 39, 1, 0, 0, 0, 3, 
	1, 1, 1, 1, 1, 1, 17, 3, 
	0, 25, 1, 19, 0, 1, 21, 0, 
	54, 23, 23, 17, 0, 1, 19, 0, 
	1, 21, 0, 54, 23, 17, 60, 15, 
	0, 66, 66, 1, 1, 1, 13, 45, 
	45, 17, 17, 0, 0, 9, 0, 0, 
	9, 0, 1, 1, 1, 1, 0, 1, 
	1, 1, 0, 11, 17, 60, 1, 66, 
	15, 19, 1, 21, 0, 3, 48, 48, 
	1, 1, 17, 1, 19, 17, 1, 19, 
	69, 17, 51, 45, 81, 19, 1, 21, 
	1, 1, 17, 1, 42, 42, 42, 42, 
	90, 151, 151, 114, 69, 94, 78, 75, 
	51, 45, 45, 156, 126, 48, 134, 1, 
	146, 75, 102, 81, 45, 138, 48, 1, 
	1, 142, 1, 87, 118, 63, 1, 1, 
	1, 130, 72, 1, 78, 84, 110, 45, 
	45, 122, 48, 98, 75, 17, 17, 0, 
	66, 48, 69, 51, 0, 5, 1, 1, 
	1, 1, 1, 0, 0, 31, 29, 27, 
	0, 31, 7, 1, 1, 1, 1, 1, 
	0, 0, 31, 1, 1, 1, 1, 0, 
	0, 33, 35, 37, 0, 0, 0, 1, 
	1, 0, 1, 1, 0, 1, 1, 1, 
	0, 57, 0, 1, 1, 1, 1, 0, 
	0, 33, 35, 37, 0, 0, 0, 0, 
	0, 33, 35, 37, 0, 0, 0, 0
};

static const int date_machine_start = 1;
static const int date_machine_first_final = 207;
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

    
#line 584 "mtime_iso8601.c"
	{
	cs = date_machine_start;
	}

#line 589 "mtime_iso8601.c"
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
#line 889 "mtime_iso8601.c"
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
