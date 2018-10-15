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
#include "grid_reg2d.h"

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

static int file_exists(const char * filename);

#ifdef HAVE_C_NETCDF

int main(void) {

  {
      if (!file_exists("iconR2B00-grid.nc"))
         return EXIT_SKIP_TEST;

      struct grid * icon_grid = read_icon_grid("iconR2B00-grid.nc");

      struct grid_search * search = yac_sphere_part_search_new(icon_grid);

      yac_delete_grid_search(search);

      yac_delete_grid(icon_grid);
   }

  {
      if ((!file_exists("iconR2B02-grid.nc")) ||
          (!file_exists("iconR2B03-grid.nc")))
         return EXIT_SKIP_TEST;

      struct grid * grid[2] = {read_icon_grid("iconR2B02-grid.nc"),
                               read_icon_grid("iconR2B03-grid.nc")};

      for (size_t i = 0; i < 2; ++i) {

        struct grid_search * search = yac_sphere_part_search_new(grid[i]);
        struct dep_list tgt_to_src_cells;

        yac_do_cell_search (search, grid[i^1], &tgt_to_src_cells);

        for (unsigned j = 0; j < tgt_to_src_cells.num_elements; ++j)
          if (tgt_to_src_cells.num_deps_per_element[j] == 0)
            PUT_ERR("ERROR in yac_do_cell_search\n");

        yac_free_dep_list(&tgt_to_src_cells);

        unsigned num_cells = yac_get_num_grid_cells(grid[i^1]);
        struct grid_cell cell;
        yac_init_grid_cell(&cell);

        for (unsigned j = 0; j < num_cells; ++j) {

          struct bounding_circle bnd_circle;

          yac_get_grid_cell2(grid[i^1], i, &cell, &bnd_circle);

          struct dep_list result_list;
          yac_do_bnd_circle_search(search, &bnd_circle, 1, &result_list);
          if (result_list.num_deps_per_element[0] == 0)
            PUT_ERR("ERROR in yac_do_bnd_circle_search\n");
          yac_free_dep_list(&result_list);
        }
        yac_free_grid_cell(&cell);

        yac_delete_grid_search(search);
      }

      yac_delete_grid(grid[0]);
      yac_delete_grid(grid[1]);
   }

   {
      struct grid * reg_grid;
      unsigned num_cells[2] = {20,20};
      unsigned cyclic[2] = {1,0};
      double coordinates_x[20];
      double coordinates_y[21];

      for (unsigned i = 0; i < 20; ++i)
         coordinates_x[i] = (0.0 + (double)i * 18.0) * YAC_RAD;

      for (unsigned i = 0; i < 21; ++i)
         coordinates_y[i] = (-90.0 + (double)i * 9.0) * YAC_RAD;

      reg_grid = yac_reg2d_grid_new(coordinates_x, coordinates_y,
                                    num_cells, cyclic);

      struct grid_search * search = yac_sphere_part_search_new(reg_grid);

      struct bounding_circle extent;
      yac_get_grid_bounding_circle(reg_grid, &extent);

      struct dep_list result_list;
      yac_do_bnd_circle_search(search, &extent, 1, &result_list);

      if (result_list.num_elements != 1)
        PUT_ERR("wrong number of elements in result list");

      if (result_list.num_deps_per_element[0] != 20*20)
        PUT_ERR("wrong number of dependencies in result list");

      yac_free_dep_list(&result_list);
      yac_delete_grid_search(search);
      yac_delete_grid(reg_grid);
   }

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
