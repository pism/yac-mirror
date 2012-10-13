/*
 * interpolation_enum.h
 *
 *  Created on: May 30, 2012
 *      Author: teresa
 */

#ifndef INTERPOLATION_ENUM_H_
#define INTERPOLATION_ENUM_H_

enum interpolation_list {
   BILINEAR           = 0,
   BICUBIC            = 1,
   AVERAGE            = 2,
   NEAREST_NEIGHBOR   = 3,
   N_NEAREST_NEIGHBOR = 4,
   CONSERVATIVE       = 5,
   INDEX_BASED        = 6,
   NO_VALUE           = 7,
   FIXED_VALUE        = 8,
   USER_DEFINED       = 9
};

char* interpolation_enum_to_string(const enum interpolation_list interpolation);

char* interpolation_int_to_string(const int interpolation);

enum interpolation_list interpolation_enum_from_string(const char* interpolation);

/**
 * Verifies if interpolation string matches one of the given interpolation
 * methods in enum.
 *
 * @return the interpolation string, or "user_defined" if string doesn't match
 */
char* verified_interpolation(const char* interpolation);

#endif /* INTERPOLATION_ENUM_H_ */
