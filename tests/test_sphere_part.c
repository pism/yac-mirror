/**
 * @file test_sphere_part.c
 *
 * @copyright Copyright  (C)  2014 DKRZ, MPI-M
 *
 * @version 1.0
 *
 * @author Moritz Hanke <hanke@dkrz.de>
 *
 */
/*
 * Keywords:
 *
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *
 * URL: https://doc.redmine.dkrz.de/YAC/html/index.html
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
 *
 */

#include <stdlib.h>
#include <stdio.h>

#include "tests.h"
#include "grid_search.h"
#include "read_icon_grid.h"
#include "grid.h"
#include "sphere_part.h"

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

int file_exists(const char * filename);

#ifdef HAVE_C_NETCDF

int main(void) {

   if (!file_exists("iconR2B00-grid.nc"))
      return EXIT_SKIP_TEST;

   struct grid * icon_grid = read_icon_grid("iconR2B00-grid.nc");

   struct grid_search * search = yac_sphere_part_search_new(icon_grid);

   yac_delete_grid_search(search);

   yac_delete_grid(icon_grid);

   return TEST_EXIT_CODE;
}

int file_exists(const char * filename) {

   FILE * file = fopen(filename, "r");

   if (file != NULL) {
      fclose(file);
      return 1;
   }
   return 0;
}

#else

int main(void) {
   return EXIT_SKIP_TEST;
}
#endif
