#include <string.h>
#include "interpolation_enum.h"

static char bilinear[] = "bilinear";
static char bicubic[] = "bicubic";
static char average[] = "average";
static char nearest_neighbor[] = "nearest_neighbor";
static char n_nearest_neighbor[] = "n-nearest_neighbor";
static char conservative[] = "conservative";
static char no_value[] = "no_value";
static char fixed_value[] = "fixed_value";
static char user_defined[] = "user_defined";
static char index_based[] = "index_based";

char* interpolation_enum_to_string(const enum interpolation_list interpolation) {
   switch (interpolation) {
   case (BILINEAR):
      return bilinear;
   case (BICUBIC):
         return bicubic;
   case (AVERAGE):
         return average;
   case (NEAREST_NEIGHBOR):
         return nearest_neighbor;
   case (N_NEAREST_NEIGHBOR):
         return n_nearest_neighbor;
   case (CONSERVATIVE):
         return conservative;
   case (NO_VALUE):
         return no_value;
   case (FIXED_VALUE):
         return fixed_value;
   case (USER_DEFINED):
         return user_defined;
   case (INDEX_BASED):
         return index_based;
   default:
      return NULL;
   }
}

char* interpolation_int_to_string(const int interpolation) {
   switch (interpolation) {
   case (0):
      return bilinear;
   case (1):
         return bicubic;
   case (2):
         return average;
   case (3):
         return nearest_neighbor;
   case (4):
         return n_nearest_neighbor;
   case (5):
         return conservative;
   case (6):
         return index_based;
   case (7):
         return no_value;
   case (8):
         return fixed_value;
   case (9):
         return user_defined;
   default:
      return NULL;
   }
}

enum interpolation_list interpolation_enum_from_string(const char* interpolation) {
   if (strcmp(interpolation, bilinear) == 0) {
      return BILINEAR;
   } else if (strcmp(interpolation, bicubic) == 0) {
      return BICUBIC;
   } else if (strcmp(interpolation, average) == 0) {
      return AVERAGE;
   } else if (strcmp(interpolation, nearest_neighbor) == 0) {
      return NEAREST_NEIGHBOR;
   } else if (strcmp(interpolation, n_nearest_neighbor) == 0) {
      return N_NEAREST_NEIGHBOR;
   } else if (strcmp(interpolation, conservative) == 0) {
      return CONSERVATIVE;
   } else if (strcmp(interpolation, no_value) == 0) {
      return NO_VALUE;
   } else if (strcmp(interpolation, fixed_value) == 0) {
      return FIXED_VALUE;
   } else if (strcmp(interpolation, user_defined) == 0) {
      return USER_DEFINED;
   } else if (strcmp(interpolation, index_based) == 0) {
      return INDEX_BASED;
   } else {
      return USER_DEFINED;
   }
}

char* verified_interpolation(const char* interpolation) {
   if (strcmp(interpolation, bilinear) == 0) {
      return bilinear;
   } else if (strcmp(interpolation, bicubic) == 0) {
      return bicubic;
   } else if (strcmp(interpolation, average) == 0) {
      return average;
   } else if (strcmp(interpolation, nearest_neighbor) == 0) {
      return nearest_neighbor;
   } else if (strcmp(interpolation, n_nearest_neighbor) == 0) {
      return n_nearest_neighbor;
   } else if (strcmp(interpolation, conservative) == 0) {
      return conservative;
   } else if (strcmp(interpolation, no_value) == 0) {
      return no_value;
   } else if (strcmp(interpolation, fixed_value) == 0) {
      return fixed_value;
   } else if (strcmp(interpolation, user_defined) == 0) {
      return user_defined;
   } else if (strcmp(interpolation, index_based) == 0) {
      return index_based;
   } else {
      return user_defined;
   }
}
