#include <stdlib.h>
#include <stdio.h>

#include "coupham.h"
#include "grid.h"
#include "points.h"
#include "interpolation.h"
#include "mask.h"

void set_source_data(double * source_data, double init_value,
                     unsigned size_x, unsigned size_y);
void convert_cell_to_corner(unsigned * search_result, struct grid * src_grid,
                            struct grid * tgt_grid,
                            struct dep_list * search_result_dep_list);

int main (void) {

   //--------------------------------------------
   // define a grid
   //--------------------------------------------

   unsigned num_source_cells[2] = {10,10};
   unsigned num_target_cells[2] = {9,9};
   unsigned cyclic[2] = {0,0};

   struct grid source_grid, target_grid;

   init_reg2d_grid(&source_grid, NULL, NULL, num_source_cells, cyclic);
   init_reg2d_grid(&target_grid, NULL, NULL, num_target_cells, cyclic);

   //--------------------------------------------
   // define points
   //--------------------------------------------

   double source_point_coordinates_x[11] = {0,1,2,3,4,5,6,7,8,9,10};
   double source_point_coordinates_y[11] = {0,1,2,3,4,5,6,7,8,9,10};
   double target_point_coordinates_x[10] = {0.5,1.5,2.5,3.5,4.5,5.5,6.5,7.5,8.5,9.5};
   double target_point_coordinates_y[10] = {0.5,1.5,2.5,3.5,4.5,5.5,6.5,7.5,8.5,9.5};

   struct points source_points, target_points;

   init_points(&source_points, &source_grid, CORNER,
               source_point_coordinates_x, source_point_coordinates_y);
   init_points(&target_points, &target_grid, CORNER,
               target_point_coordinates_x, target_point_coordinates_y);

   //--------------------------------------------
   // initialise interpolation
   //--------------------------------------------

   unsigned search_result[100];
   struct dep_list search_result_dep_list;
   unsigned search_id;

   struct interpolation interpolation;

   search_id = search_init(*get_point_grid(&source_points));

   do_point_search(*get_point_grid(&target_points),
                   search_id, search_result);

   convert_cell_to_corner(search_result, &source_grid, &target_grid,
                          &search_result_dep_list);

   init_interpolation(&interpolation, *get_point_grid(&source_points),
                      *get_point_grid(&target_points),
                      *(struct const_dep_list*)&search_result_dep_list,
                      AVERAGE);

   //--------------------------------------------
   // define mask
   //--------------------------------------------

   unsigned source_mask_data[11][11] = {{0}};
   unsigned target_mask_data[10][10] = {{0}};

   struct mask source_mask, target_mask;

   for (unsigned i = 0; i < 5; ++i)
      for (unsigned j = 0; j < 5; ++j)
         source_mask_data[i][j] = 1;

   for (unsigned i = 5; i < 10; ++i)
      for (unsigned j = 5; j < 10; ++j)
         target_mask_data[i][j] = 1;

   init_mask(&source_mask, SOURCE, &source_grid, CORNER, (unsigned*)source_mask_data);
   init_mask(&target_mask, TARGET, &target_grid, CORNER, (unsigned*)target_mask_data);

   //--------------------------------------------
   // apply mask
   //--------------------------------------------

   apply_mask(source_mask, PARTIAL_NO, source_points, target_points, &interpolation);
   apply_mask(target_mask, NOVALUE, source_points, target_points, &interpolation);

   //--------------------------------------------
   // interpolate data
   //--------------------------------------------

   double source_data[11][11];
   double target_data[10][10];

   set_source_data((double*)source_data, 0.1, 11, 11);

   do_interpolation(interpolation, (double*)source_data, (double*)target_data);

   free_search(search_id);
   free_interpolation(&interpolation);
   free_dep_list(&search_result_dep_list);
   free_points(&source_points);
   free_points(&target_points);
   free_grid(&source_grid);
   free_grid(&target_grid);

   return EXIT_SUCCESS;
}

void set_source_data(double * source_data, double init_value,
                     unsigned size_x, unsigned size_y) {

   for (unsigned i = 0; i < size_x; ++i)
      for (unsigned j = 0; j < size_y; ++j)
         source_data[i + j * size_x] = init_value;
}

void convert_cell_to_corner(unsigned * search_result, struct grid * src_grid,
                            struct grid * tgt_grid,
                            struct dep_list * search_result_dep_list) {

   unsigned i, j;
   unsigned * num_src_per_tgt;
   unsigned num_target_corners;
   unsigned num_total_src_deps;

   num_target_corners = get_num_grid_corners(*tgt_grid);

   num_src_per_tgt = calloc (num_target_corners, sizeof(num_src_per_tgt[0]));

   num_total_src_deps = 0;

   for (i = 0; i < num_target_corners; ++i) {
      if (search_result[i] != (unsigned)-1) {
      
         num_src_per_tgt[i] = get_num_cell_corners(*src_grid, search_result[i]);
         num_total_src_deps += num_src_per_tgt[i];
      } else {
         num_src_per_tgt[i] = 0;
      }
   }

   unsigned * tgt_to_src;
   unsigned const * curr_src_corners;

   tgt_to_src = malloc (num_total_src_deps * sizeof (tgt_to_src[0]));
   num_total_src_deps = 0;

   for (i = 0; i < num_target_corners; ++i) {

      if (search_result[i] != (unsigned)-1) {

         curr_src_corners = get_cell_corner_indices (*src_grid, search_result[i]);
         for (j = 0; j < num_src_per_tgt[i]; ++j) {

            tgt_to_src[num_total_src_deps++] = curr_src_corners[j];
         }
      }
   }

   init_dep_list(search_result_dep_list);
   set_dependencies(search_result_dep_list, num_target_corners,
                    num_src_per_tgt, tgt_to_src);
}
