/**
 * @file test_read_mpiom.c
 *
 * @copyright Copyright  (C)  2013 DKRZ, MPI-M
 *
 * @version 1.0
 *
 * @author Moritz Hanke <hanke@dkrz.de>
 *         Rene Redler  <rene.redler@mpimet.mpg.de>
 *
 */
/*
 * Keywords:
 *
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler  <rene.redler@mpimet.mpg.de>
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
#include <string.h>
#include <math.h>

#include "tests.h"
#include "read_mpiom_grid.h"
#include "grid.h"
#include "grid2vtk.h"

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

static int file_exists(const char * filename);

#ifdef HAVE_C_NETCDF
int main(void) {

   struct grid * mpiom_grid;

   if (!file_exists("GR30_lsm.nc"))
      return EXIT_SKIP_TEST;

   mpiom_grid = read_mpiom_grid("GR30_lsm.nc");

   if (yac_get_num_grid_cells(mpiom_grid) != 12120)
      PUT_ERR("wrong number of grid cells");

#define WRITE_VTK_GRID_FILE
#ifdef WRITE_VTK_GRID_FILE
   yac_write_grid_to_file(mpiom_grid, "mpiom");
#endif // WRITE_VTK_GRID_FILE

   yac_delete_grid(mpiom_grid);

   return TEST_EXIT_CODE;
}

static int file_exists(const char * filename) {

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

