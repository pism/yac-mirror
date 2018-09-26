/**
 * @file test_generate_cubed_sphere.c
 *
 * @copyright Copyright  (C)  2015 DKRZ, MPI-M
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

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "tests.h"
#include "generate_cubed_sphere.h"
#include "grid.h"
#include "grid2vtk.h"

int main(void) {

  unsigned n = 20;

   struct grid * cube_grid = generate_cubed_sphere_grid(n);

   if (yac_get_num_grid_cells(cube_grid) != n * n * 6)
     PUT_ERR("ERROR: wrong number of cells\n");

   if (yac_get_num_grid_corners(cube_grid) != n * n * 6 + 2)
     PUT_ERR("ERROR: wrong number of grid vertices\n")

#define WRITE_VTK_GRID_FILE
#ifdef WRITE_VTK_GRID_FILE
   yac_write_grid_to_file(cube_grid, "cubed_sphere");
#endif // WRITE_VTK_GRID_FILE

   yac_delete_grid(cube_grid);

   return TEST_EXIT_CODE;
}
