/**
 * @file location.c
 *
 * @copyright Copyright  (C)  2013 Moritz Hanke <hanke@dkrz.de>
 *                                 Rene Redler <rene.redler@mpimet.mpg.de>
 *                                 Thomas Jahns <jahns@dkrz.de>
 *
 * @version 1.0
 * @author Moritz Hanke <hanke@dkrz.de>
 *         Rene Redler <rene.redler@mpimet.mpg.de>
 *         Thomas Jahns <jahns@dkrz.de>
 */
/*
 * Keywords:
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler <rene.redler@mpimet.mpg.de>
 *             Thomas Jahns <jahns@dkrz.de>
 * URL: https://dkrz-sw.gitlab-pages.dkrz.de/yac/
 *
 * This file is part of YAC.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are  permitted provided that the following conditions are
 * met:
 *
 * Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
 *
 * Redistributions in binary form must reproduce the above copyright
 * notice, this list of conditions and the following disclaimer in the
 * documentation and/or other materials provided with the distribution.
 *
 * Neither the name of the DKRZ GmbH nor the names of its contributors
 * may be used to endorse or promote products derived from this software
 * without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS
 * IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
 * TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
 * PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER
 * OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */
#include <stdio.h>
#include <string.h>

#include "location.h"
#include "utils_common.h"

struct yac_name_type_pair
  yac_location_name_type_pair[] =
  {{.name = "CELL",      .type = YAC_LOC_CELL},
   {.name = "CORNER",    .type = YAC_LOC_CORNER},
   {.name = "EDGE",      .type = YAC_LOC_EDGE},
   {.name = "UNDEFINED", .type = YAC_LOC_UNDEFINED}};
enum  {YAC_LOCATION_COUNT =
         sizeof(yac_location_name_type_pair) /
         sizeof(yac_location_name_type_pair[0])};

enum yac_location yac_str2loc(char const * location_str) {

  int location =
    yac_name_type_pair_get_type(
      yac_location_name_type_pair, YAC_LOCATION_COUNT, location_str);

  YAC_ASSERT(location != INT_MAX, "ERROR(yac_str2loc): invalid location")

  return (enum yac_location)location;
}

char const * yac_loc2str(enum yac_location location) {

  char const * location_str =
    yac_name_type_pair_get_name(
      yac_location_name_type_pair, YAC_LOCATION_COUNT, location);
  YAC_ASSERT(location_str,
    "ERROR(yac_loc2str): location must be one of "
    "YAC_LOC_CORNER/YAC_LOC_EDGE/YAC_LOC_CELL/YAC_LOC_UNDEFINED.")

  return location_str;
}

enum yac_location yac_get_location(int const location) {

  YAC_ASSERT(
    (location == YAC_LOC_CELL) || (location == YAC_LOC_CORNER) ||
    (location == YAC_LOC_EDGE) || (location == YAC_LOC_UNDEFINED),
    "ERROR(get_location): location must be one of "
    "YAC_LOC_CORNER/YAC_LOC_EDGE/YAC_LOC_CELL/YAC_LOC_UNDEFINED.")

  return (enum yac_location) location;
}
