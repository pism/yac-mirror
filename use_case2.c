#include <stdlib.h>
#include <stdio.h>

#include "coupham.h"
#include "grid.h"
#include "points.h"
#include "interpolation.h"
#include "mask.h"

void set_source_data(double * source_data, double init_value,
                     unsigned size_x, unsigned size_y);

int main (void) {

   //--------------------------------------------
   // define a grid
   //--------------------------------------------

   double source_grid_coordinates_x[11] = {0,1,2,3,4,5,6,7,8,9,10};
   double source_grid_coordinates_y[11] = {0,1,2,3,4,5,6,7,8,9,10};

   unsigned num_source_cells[2] = {10,10};
   unsigned num_target_cells[2] = {9,9};
   unsigned cyclic[2] = {0,0};

   struct grid source_grid, target_grid;

   init_reg2d_grid(&source_grid, source_grid_coordinates_x, source_grid_coordinates_y,
                   num_source_cells, cyclic);
   init_reg2d_grid(&target_grid, NULL, NULL, num_target_cells, cyclic);

   //--------------------------------------------
   // define points
   //--------------------------------------------

   double target_point_coordinates_x[10] = {0.5,1.5,2.5,3.5,4.5,5.5,6.5,7.5,8.5,9.5};
   double target_point_coordinates_y[10] = {0.5,1.5,2.5,3.5,4.5,5.5,6.5,7.5,8.5,9.5};

   struct points source_points_cell, source_points_corner, source_points_edge,
                 target_points;
   struct points source_points[3];

   init_points(&source_points_corner, &source_grid, CORNER, NULL, NULL);
   init_points(&source_points_cell, &source_grid, CELL, NULL, NULL);
   init_points(&source_points_edge, &source_grid, EDGE, NULL, NULL);
   init_points(&target_points, &target_grid, CORNER,
               target_point_coordinates_x, target_point_coordinates_y);

   source_points[0] = source_points_corner;
   source_points[1] = source_points_cell;
   source_points[2] = source_points_edge;
   //--------------------------------------------
   // initialise interpolation
   //--------------------------------------------

   unsigned tgt_to_src_cell[10][10];
   unsigned num_src_cells_per_tgt[10][10];
   struct dep_list search_result_dep_list;
   unsigned search_id;

   struct interpolation interpolation;

   search_id = search_init(source_grid);

   do_point_search(*get_point_grid(&target_points),
                    search_id, (unsigned*)tgt_to_src_cell);

   for (unsigned i = 0; i < 10 * 10; ++i)
      ((unsigned*)&num_src_cells_per_tgt[0][0])[i] = 1;
   set_dependencies(&search_result_dep_list, 10*10, (unsigned*)num_src_cells_per_tgt,
                    (unsigned*)tgt_to_src_cell);

   init_interpolation_ps(&interpolation, source_points, 3, target_points,
                         *(struct const_dep_list*)&search_result_dep_list,
                         CORNER_CELL_EDGE_AVG);

   //--------------------------------------------
   // interpolate data
   //--------------------------------------------

   double source_data_corner[11][11];
   double source_data_cell[10][10];
   double source_data_edge[220];
   double * source_data[3];
   double target_data[10][10];

   set_source_data((double*)source_data_corner, 0.1, 11, 11);
   set_source_data((double*)source_data_cell, 0.1, 10, 10);
   set_source_data((double*)source_data_edge, 0.1, 220, 1);

   source_data[0] = &(source_data_corner[0][0]);
   source_data[1] = &(source_data_cell[0][0]);
   source_data[2] = &(source_data_edge[0]);

   do_interpolation(interpolation, (double**)source_data, (double*)target_data);

   free_search(search_id);
   free_interpolation(&interpolation);
   free_dep_list(&search_result_dep_list);
   free_points(&source_points_corner);
   free_points(&source_points_cell);
   free_points(&source_points_edge);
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
