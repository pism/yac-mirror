#include <stdlib.h>
#include <stdio.h>

#include "coupham.h"
#include "grid.h"
#include "points.h"
#include "interpolation.h"
#include "mask.h"

void test_mask_3x3_to_2x2 (struct interpolation interpolation,
                           struct grid * grid, enum location point_location,
                           unsigned * mask_data, double undef_value,
                           enum mask_type type, enum mask_handling handling,
                           struct points src_points, struct points tgt_points,
                           double src_data[9], double tgt_data[4],
                           double ref_tgt_data[4]);

void test_masks_3x3_to_2x2 (struct interpolation interpolation,
                            struct grid * src_grid, struct grid * tgt_grid,
                            enum location src_point_location, enum location tgt_point_location,
                            unsigned * src_mask_data, unsigned * tgt_mask_data,
                            double src_undef_value, double tgt_undef_value,
                            enum mask_handling src_handling, enum mask_handling tgt_handling,
                            struct points src_points, struct points tgt_points,
                            double src_data[9], double tgt_data[4],
                            double ref_tgt_data[4]);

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

   { // TARGET + NOVALUE

      unsigned mask_data[4] = {0,1,0,1};
      double src_points_data[9] = {2,2,2,2,2,2,2,2,2};
      double tgt_points_data[4] = {-1,-1,-1,-1};
      double ref_tgt_points_data[4] = {2,-1,2,-1};

      test_mask_3x3_to_2x2 (interpolation, &tgt_grid, CELL, mask_data, 
                            1337, TARGET, NOVALUE, src_points, tgt_points,
                            src_points_data, tgt_points_data,
                            ref_tgt_points_data);
   }

   { // TARGET + UNDEF

      unsigned mask_data[4] = {0,1,0,1};
      double src_points_data[9] = {2,2,2,2,2,2,2,2,2};
      double tgt_points_data[4];
      double ref_tgt_points_data[4] = {2,1337,2,1337};

      test_mask_3x3_to_2x2 (interpolation, &tgt_grid, CELL, mask_data, 
                            1337, TARGET, UNDEF, src_points, tgt_points,
                            src_points_data, tgt_points_data,
                            ref_tgt_points_data);
   }

   { // SOURCE + UNDEF
      unsigned mask_data[9] = {1,1,0,1,1,0,0,0,0};
      double src_points_data[9] = {2,2,2,2,2,2,2,2,2};
      double tgt_points_data[4] = {-1,-1,-1,-1};
      double ref_tgt_points_data[4] = {1337,1337,1337,1337};

      test_mask_3x3_to_2x2 (interpolation, &src_grid, CORNER, mask_data, 
                            1337, SOURCE, UNDEF, src_points, tgt_points,
                            src_points_data, tgt_points_data,
                            ref_tgt_points_data);
   }

   { // SOURCE + PARTIAL_NO 1
      unsigned mask_data[9] = {1,1,1,0,0,0,0,0,0};
      double src_points_data[9] = {2,2,2,2,2,2,2,2,2};
      double tgt_points_data[4] = {-1,-1,-1,-1};
      double ref_tgt_points_data[4] = {1,1,2,2};

      test_mask_3x3_to_2x2 (interpolation, &src_grid, CORNER, mask_data, 
                            1337, SOURCE, PARTIAL_NO, src_points, tgt_points,
                            src_points_data, tgt_points_data,
                            ref_tgt_points_data);
   }

   { // SOURCE + PARTIAL_NO 2
      unsigned mask_data[9] = {1,1,0,1,1,0,0,0,0};
      double src_points_data[9] = {2,2,2,2,2,2,2,2,2};
      double tgt_points_data[4] = {-1,-1,-1,-1};
      double ref_tgt_points_data[4] = {-1,1,1,1.5};

      test_mask_3x3_to_2x2 (interpolation, &src_grid, CORNER, mask_data, 
                            1337, SOURCE, PARTIAL_NO, src_points, tgt_points,
                            src_points_data, tgt_points_data,
                            ref_tgt_points_data);
   }

   { // SOURCE + NOVALUE
      unsigned mask_data[9] = {1,1,0,1,1,0,0,0,0};
      double src_points_data[9] = {2,2,2,2,2,2,2,2,2};
      double tgt_points_data[4] = {-1,-1,-1,-1};
      double ref_tgt_points_data[4] = {-1,-1,-1,-1};

      test_mask_3x3_to_2x2 (interpolation, &src_grid, CORNER, mask_data, 
                            1337, SOURCE, NOVALUE, src_points, tgt_points,
                            src_points_data, tgt_points_data,
                            ref_tgt_points_data);
   }

   { // SOURCE + UNDEF
      unsigned mask_data[9] = {1,1,0,1,1,0,0,0,0};
      double src_points_data[9] = {2,2,2,2,2,2,2,2,2};
      double tgt_points_data[4] = {-1,-1,-1,-1};
      double ref_tgt_points_data[4] = {1337,1337,1337,1337};

      test_mask_3x3_to_2x2 (interpolation, &src_grid, CORNER, mask_data, 
                            1337, SOURCE, UNDEF, src_points, tgt_points,
                            src_points_data, tgt_points_data,
                            ref_tgt_points_data);
   }

   { // (SOURCE + UNDEF) + (TARGET + UNDEF)
      unsigned src_mask_data[9] = {1,0,0,0,0,0,0,0,0};
      unsigned tgt_mask_data[4] = {0,0,0,1};
      double src_points_data[9] = {2,2,2,2,2,2,2,2,2};
      double tgt_points_data[4] = {-1,-1,-1,-1};
      double ref_tgt_points_data[4] = {1337,2,2,-1337};

      test_masks_3x3_to_2x2 (interpolation, &src_grid, &tgt_grid,
                             CORNER, CELL, src_mask_data, tgt_mask_data,
                             1337, -1337, UNDEF, UNDEF,
                             src_points, tgt_points,
                             src_points_data, tgt_points_data,
                             ref_tgt_points_data);
   }

   { // (SOURCE + NOVALUE) + (TARGET + NOVALUE)
      unsigned src_mask_data[9] = {1,0,0,0,0,0,0,0,0};
      unsigned tgt_mask_data[4] = {0,0,0,1};
      double src_points_data[9] = {2,2,2,2,2,2,2,2,2};
      double tgt_points_data[4] = {-1,-1,-1,-1};
      double ref_tgt_points_data[4] = {-1,2,2,-1};

      test_masks_3x3_to_2x2 (interpolation, &src_grid, &tgt_grid,
                             CORNER, CELL, src_mask_data, tgt_mask_data,
                             1337, -1337, NOVALUE, NOVALUE,
                             src_points, tgt_points,
                             src_points_data, tgt_points_data,
                             ref_tgt_points_data);
   }

   { // (SOURCE + UNDEF) + (TARGET + NOVALUE)
      unsigned src_mask_data[9] = {1,0,0,0,0,0,0,0,0};
      unsigned tgt_mask_data[4] = {0,0,0,1};
      double src_points_data[9] = {2,2,2,2,2,2,2,2,2};
      double tgt_points_data[4] = {-1,-1,-1,-1};
      double ref_tgt_points_data[4] = {1337,2,2,-1};

      test_masks_3x3_to_2x2 (interpolation, &src_grid, &tgt_grid,
                             CORNER, CELL, src_mask_data, tgt_mask_data,
                             1337, -1337, UNDEF, NOVALUE,
                             src_points, tgt_points,
                             src_points_data, tgt_points_data,
                             ref_tgt_points_data);
   }

   { // (SOURCE + PARTIAL_NO) + (TARGET + NOVALUE)
      unsigned src_mask_data[9] = {1,1,0,1,1,0,0,0,0};
      unsigned tgt_mask_data[4] = {0,0,0,1};
      double src_points_data[9] = {2,2,2,2,2,2,2,2,2};
      double tgt_points_data[4] = {-1,-1,-1,-1};
      double ref_tgt_points_data[4] = {-1,1,1,-1};

      test_masks_3x3_to_2x2 (interpolation, &src_grid, &tgt_grid,
                             CORNER, CELL, src_mask_data, tgt_mask_data,
                             1337, -1337, PARTIAL_NO, NOVALUE,
                             src_points, tgt_points,
                             src_points_data, tgt_points_data,
                             ref_tgt_points_data);
   }

   { // (SOURCE + PARTIAL_NO) + (TARGET + UNDEF)
      unsigned src_mask_data[9] = {1,1,0,1,1,0,0,0,0};
      unsigned tgt_mask_data[4] = {0,0,0,1};
      double src_points_data[9] = {2,2,2,2,2,2,2,2,2};
      double tgt_points_data[4] = {-1,-1,-1,-1};
      double ref_tgt_points_data[4] = {-1,1,1,-1337};

      test_masks_3x3_to_2x2 (interpolation, &src_grid, &tgt_grid,
                             CORNER, CELL, src_mask_data, tgt_mask_data,
                             1337, -1337, PARTIAL_NO, UNDEF,
                             src_points, tgt_points,
                             src_points_data, tgt_points_data,
                             ref_tgt_points_data);
   }

   { // (SOURCE + PARTIAL_UN) + (TARGET + NOVALUE)
      unsigned src_mask_data[9] = {1,1,0,1,1,0,0,0,0};
      unsigned tgt_mask_data[4] = {0,0,0,1};
      double src_points_data[9] = {2,2,2,2,2,2,2,2,2};
      double tgt_points_data[4] = {-1,-1,-1,-1};
      double ref_tgt_points_data[4] = {1337,1,1,-1};

      test_masks_3x3_to_2x2 (interpolation, &src_grid, &tgt_grid,
                             CORNER, CELL, src_mask_data, tgt_mask_data,
                             1337, -1337, PARTIAL_UN, NOVALUE,
                             src_points, tgt_points,
                             src_points_data, tgt_points_data,
                             ref_tgt_points_data);
   }

   { // (SOURCE + PARTIAL_UN) + (TARGET + UNDEF)
      unsigned src_mask_data[9] = {1,1,0,1,1,0,0,0,0};
      unsigned tgt_mask_data[4] = {0,0,0,1};
      double src_points_data[9] = {2,2,2,2,2,2,2,2,2};
      double tgt_points_data[4] = {-1,-1,-1,-1};
      double ref_tgt_points_data[4] = {1337,1,1,-1337};

      test_masks_3x3_to_2x2 (interpolation, &src_grid, &tgt_grid,
                             CORNER, CELL, src_mask_data, tgt_mask_data,
                             1337, -1337, PARTIAL_UN, UNDEF,
                             src_points, tgt_points,
                             src_points_data, tgt_points_data,
                             ref_tgt_points_data);
   }

   return EXIT_SUCCESS;
}

void test_mask_3x3_to_2x2 (struct interpolation interpolation,
                           struct grid * grid, enum location point_location,
                           unsigned * mask_data, double undef_value,
                           enum mask_type type, enum mask_handling handling,
                           struct points src_points, struct points tgt_points,
                           double src_data[9], double tgt_data[4],
                           double ref_tgt_data[4]) {

   struct interpolation interpolation_copy;

   // make a local copy of the interpolation
   copy_interpolation (interpolation, &interpolation_copy);

   struct mask mask;

   // initialise mask data
   init_mask (&mask, type, grid, point_location, mask_data);
   set_undef_value(&mask, undef_value);

   // apply the mask to the interpolation results
   apply_mask(mask, handling, src_points, tgt_points, &interpolation_copy);

   // do the actual interpolation
   do_interpolation(interpolation_copy, src_data, tgt_data);

   unsigned i;

   // check results of the interpolation
   for (i = 0; i < 4; ++i)
      if (tgt_data[i] != ref_tgt_data[i])
         fputs("error in interpolation result after applying mask\n",stderr);

   free_interpolation(&interpolation_copy);
}

void test_masks_3x3_to_2x2 (struct interpolation interpolation,
                            struct grid * src_grid, struct grid * tgt_grid,
                            enum location src_point_location, enum location tgt_point_location,
                            unsigned * src_mask_data, unsigned * tgt_mask_data,
                            double src_undef_value, double tgt_undef_value,
                            enum mask_handling src_handling, enum mask_handling tgt_handling,
                            struct points src_points, struct points tgt_points,
                            double src_data[9], double tgt_data[4],
                            double ref_tgt_data[4]) {

   struct interpolation interpolation_copy;

   // make a local copy of the interpolation
   copy_interpolation (interpolation, &interpolation_copy);

   struct mask src_mask;
   struct mask tgt_mask;

   // initialise mask data
   init_mask (&src_mask, SOURCE, src_grid, src_point_location, src_mask_data);
   set_undef_value(&src_mask, src_undef_value);
   init_mask (&tgt_mask, TARGET, tgt_grid, tgt_point_location, tgt_mask_data);
   set_undef_value(&tgt_mask, tgt_undef_value);

   // apply the mask to the interpolation results
   apply_mask(src_mask, src_handling, src_points, tgt_points, &interpolation_copy);
   apply_mask(tgt_mask, tgt_handling, src_points, tgt_points, &interpolation_copy);

   // do the actual interpolation
   do_interpolation(interpolation_copy, src_data, tgt_data);

   unsigned i;

   // check results of the interpolation
   for (i = 0; i < 4; ++i)
      if (tgt_data[i] != ref_tgt_data[i])
         fputs("error in interpolation result after applying mask\n",stderr);

   free_interpolation(&interpolation_copy);
}
