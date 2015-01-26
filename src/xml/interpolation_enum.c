/**
 * @file interpolation_enum.c
 *
 * @copyright Copyright  (C)  2013 Rene Redler <rene.redler@mpimet.mpg.de>
 *                                 Teresa Holfeld <teresa.holfeld@zmaw.de>
 *
 * @version 1.0
 * @author Rene Redler <rene.redler@mpimet.mpg.de>
 *         Teresa Holfeld <teresa.holfeld@zmaw.de>
 */
/*
 * Keywords:
 * Maintainer: Rene Redler <rene.redler@mpimet.mpg.de>
 *             Teresa Holfeld <teresa.holfeld@zmaw.de>
 * URL: https://redmine.dkrz.de/doc/YAC/html/index.html
 *
 * This file is part of YAC.
 *
 * YAC is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * YAC is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with YAC.  If not, see <http://www.gnu.org/licenses/gpl.txt>.
 */

#include <string.h>
#include "interpolation_enum.h"

static char bilinear[]           = "bilinear";
static char bicubic[]            = "bicubic";
static char average[]            = "average";
static char n_nearest_neighbor[] = "n-nearest_neighbor";
static char conservative[]       = "conservative";
static char patch_recovery[]     = "patch_recovery";
static char fixed_value[]        = "fixed_value";
static char user_defined[]       = "user_defined";
static char index_based[]        = "index_based";
static char check[]              = "check";

char * yac_interpolation_enum_to_string(const enum yac_interpolation_list interpolation) {
   switch (interpolation) {
   case (BILINEAR):
      return bilinear;
   case (BICUBIC):
         return bicubic;
   case (AVERAGE):
         return average;
   case (N_NEAREST_NEIGHBOR):
         return n_nearest_neighbor;
   case (CONSERVATIVE):
         return conservative;
   case (PATCH_RECOVERY):
         return patch_recovery;
   case (FIXED_VALUE):
         return fixed_value;
   case (USER_DEFINED):
         return user_defined;
   case (INDEX_BASED):
         return index_based;
   case (CHECK):
         return check;
   default:
      return NULL;
   }
}

char * yac_interpolation_int_to_string(const int interpolation) {
   switch (interpolation) {
   case (0):
      return bilinear;
   case (1):
         return bicubic;
   case (2):
         return average;
   case (3):
         return n_nearest_neighbor;
   case (4):
         return conservative;
   case (5):
         return index_based;
   case (6):
         return patch_recovery;
   case (7):
         return fixed_value;
   case (8):
         return user_defined;
   case (9):
         return check;
   default:
      return NULL;
   }
}

enum yac_interpolation_list yac_interpolation_enum_from_string(const char * interpolation) {
   if (strcmp(interpolation, bilinear) == 0) {
      return BILINEAR;
   } else if (strcmp(interpolation, bicubic) == 0) {
      return BICUBIC;
   } else if (strcmp(interpolation, average) == 0) {
      return AVERAGE;
   } else if (strcmp(interpolation, n_nearest_neighbor) == 0) {
      return N_NEAREST_NEIGHBOR;
   } else if (strcmp(interpolation, conservative) == 0) {
      return CONSERVATIVE;
   } else if (strcmp(interpolation, patch_recovery) == 0) {
      return PATCH_RECOVERY;
   } else if (strcmp(interpolation, fixed_value) == 0) {
      return FIXED_VALUE;
   } else if (strcmp(interpolation, user_defined) == 0) {
      return USER_DEFINED;
   } else if (strcmp(interpolation, index_based) == 0) {
      return INDEX_BASED;
   } else if (strcmp(interpolation, check) == 0) {
      return CHECK;
   } else {
      return USER_DEFINED;
   }
}

char * yac_verified_interpolation(const char * interpolation) {
   if (strcmp(interpolation, bilinear) == 0) {
      return bilinear;
   } else if (strcmp(interpolation, bicubic) == 0) {
      return bicubic;
   } else if (strcmp(interpolation, average) == 0) {
      return average;
   } else if (strcmp(interpolation, n_nearest_neighbor) == 0) {
      return n_nearest_neighbor;
   } else if (strcmp(interpolation, conservative) == 0) {
      return conservative;
   } else if (strcmp(interpolation, patch_recovery) == 0) {
      return patch_recovery;
   } else if (strcmp(interpolation, fixed_value) == 0) {
      return fixed_value;
   } else if (strcmp(interpolation, user_defined) == 0) {
      return user_defined;
   } else if (strcmp(interpolation, index_based) == 0) {
      return index_based;
   } else if (strcmp(interpolation, check) == 0) {
      return check;
   } else {
      return user_defined;
   }
}
