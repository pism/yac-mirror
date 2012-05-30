#include <string.h>

static char bilinear[] = "bilinear";
static char bicubic[] = "bicubic";
static char nearest_neighbor[] = "nearest_neighbor";
static char n_nearest_neighbor[] = "n-nearest_neighbor";
static char conservative[] = "conservative";
static char no_value[] = "no_value";
static char fixed_value[] = "fixed_value";
static char user_defined[] = "user_defined";
static char index_based[] = "index_based";

enum interpolation {
   BILINEAR           = 0,
   BICUBIC            = 1,
   NEAREST_NEIGHBOR   = 2,
   N_NEAREST_NEIGHBOR = 3,
   CONSERVATIVE       = 4,
   NO_VALUE           = 5,
   FIXED_VALUE        = 6,
   USER_DEFINED       = 7,
   INDEX_BASED        = 8
};

char* interpolation_enum_to_string(enum interpolation interpolation) {
   switch (interpolation) {
   case (BILINEAR):
      return bilinear;
   case (BICUBIC):
         return bicubic;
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

char* interpolation_int_to_string(int interpolation) {
   switch (interpolation) {
   case (0):
      return bilinear;
   case (1):
         return bicubic;
   case (2):
         return nearest_neighbor;
   case (3):
         return n_nearest_neighbor;
   case (4):
         return conservative;
   case (5):
         return no_value;
   case (6):
         return fixed_value;
   case (7):
         return user_defined;
   case (8):
         return index_based;
   default:
      return NULL;
   }
}

/**
 * Verifies if interpolation string matches one of the given interpolation
 * methods in enum.
 *
 * @return the interpolation string, or "user_defined" if string doesn't match
 */
char* verified_interpolation(const char* interpolation) {
   if (strcmp(interpolation, bilinear) == 0) {
      return bilinear;
   } else if (strcmp(interpolation, bicubic) == 0) {
      return bicubic;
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
