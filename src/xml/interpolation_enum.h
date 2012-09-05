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
   NEAREST_NEIGHBOR   = 2,
   N_NEAREST_NEIGHBOR = 3,
   CONSERVATIVE       = 4,
   NO_VALUE           = 5,
   FIXED_VALUE        = 6,
   USER_DEFINED       = 7,
   INDEX_BASED        = 8,
   AVERAGE            = 9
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
