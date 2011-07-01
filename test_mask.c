#include <stdlib.h>
#include <stdio.h>

#include "coupham.h"
#include "grid.h"
#include "points.h"
#include "interpolation.h"
#include "mask.h"

int main (void) {

   double src_points_coord_x[3] = {0,1,2};
   double src_points_coord_y[3] = {0,1,2};
   double tgt_points_coord_x[2] = {0.1,1.1};
   double tgt_points_coord_y[2] = {0.1,1.1};
   unsigned num_cells[2] = {2,2};
   unsigned cyclic[2] = {0,0};
   struct grid src_grid, tgt_grid;
   struct points tgt_points, src_points;
   unsigned search_results[4];
   struct dep_list search_results_dep_list;
   struct interpolation interpolation;
   double src_points_data[9] = {2,2,2,2,2,2,2,2,2};
   double tgt_points_data[4];

   { // set up data structures required for the testing the mask

      // initialise target grid (since we are doing a point search
      // we do not need to provide the coordinate data for the grid)
      init_reg2d_grid(&src_grid, NULL, NULL, num_cells, cyclic);
      init_points(&src_points, &src_grid, CORNER, src_points_coord_x, src_points_coord_y);

      // initialise target grid (since we are doing a point search
      // we do not need to provide the coordinate data for the grid)
      init_reg2d_grid(&tgt_grid, NULL, NULL, num_cells, cyclic);
      init_points(&tgt_points, &tgt_grid, CELL, tgt_points_coord_x, tgt_points_coord_y);

      // do the search
      do_point_search(*get_point_grid(&tgt_points),
                      search_init(*get_point_grid(&src_points)),
                      search_results);

      // convert from cell base to point base results
      {
         unsigned i, j, num_interpolated_points;
         unsigned * num_src_per_tgt;

         num_src_per_tgt = calloc (4, sizeof(num_src_per_tgt[0]));

         for (i = 0, num_interpolated_points = 0; i < 4; ++i) {
            if (search_results[i] != (unsigned)-1) {
            
               ++num_interpolated_points;
               num_src_per_tgt[i] = 4;
            } else {
               num_src_per_tgt[i] = 0;
            }
         }

         unsigned * tgt_to_src, num_total_src_deps;
         unsigned const * curr_src_corners;
         tgt_to_src = malloc (4 * num_interpolated_points * sizeof (tgt_to_src[0]));
         num_total_src_deps = 0;

         for (i = 0; i < 4; ++i) {
            if (search_results[i] != (unsigned)-1) {

               curr_src_corners = get_cell_corner_indices (*get_point_grid(&src_points),
                                                           search_results[i]);
               for (j = 0; j < 4; ++j) {

                  tgt_to_src[num_total_src_deps++] = curr_src_corners[j];
               }
            }
         }

         init_dep_list(&search_results_dep_list);
         set_dependencies(&search_results_dep_list, 4, num_src_per_tgt, tgt_to_src);
      }

      // do the interpolation
      init_interpolation(&interpolation, *get_point_grid(&src_points),
                         *get_point_grid(&tgt_points),
                         *(struct const_dep_list*)&search_results_dep_list,
                         AVERAGE);
   }

   { // actual testing

      unsigned mask_data[4] = {0,1,0,1};
      struct mask mask;

      init_mask (&mask, TARGET, &tgt_grid, CELL, mask_data);

      set_undef_value(&mask, 1337);

      apply_mask(mask, NOVALUE, src_points, tgt_points, &interpolation);

      do_interpolation(interpolation, src_points_data, tgt_points_data);

      double ref_tgt_points_data2[4] = {2,1337,2,1337};
      unsigned i;

      for (i = 0; i < 4; ++i)
         if (tgt_points_data[i] != ref_tgt_points_data2[i])
            puts("error in interpolation result after applying mask");
   }

   return EXIT_SUCCESS;
}

