#include "tests.h"
#include "grid.h"
#include "grid_reg2d.h"
#include "points.h"

int main (void) {

   { // testing points that are defined on the corners of the base grid
      //---------------
      // setup
      //---------------
      double grid_coord_x[3] = {0,1,2};
      double grid_coord_y[3] = {0,1,2};
      double points_coord_x[3] = {0.1,1.1,2.1};
      double points_coord_y[3] = {0.1,1.1,2.1};
      unsigned num_cells[2] = {2,2};
      unsigned cyclic[2] = {0,0};
      struct grid reg_grid;
      struct points points;
      struct grid * point_grid;
      unsigned coordinate_array_sizes[2];
      unsigned ref_coordinate_array_sizes[2] = {3, 3};

      init_reg2d_grid(&reg_grid, grid_coord_x, grid_coord_y, num_cells, cyclic);

      //---------------
      // testing
      //---------------
      init_points(&points, &reg_grid, CORNER, points_coord_x, points_coord_y);

      point_grid = get_point_grid(&points);

      if (get_num_grid_corners(*point_grid) != 9) PUT_ERR("error in get_num_grid_corners\n")
      if (get_num_grid_cells(*point_grid) != 4) PUT_ERR("error in get_num_grid_cells\n")
      if (get_num_grid_edges(point_grid) != 12) PUT_ERR("error in get_num_grid_edges\n")

      get_coordinate_array_sizes(reg_grid, CORNER, coordinate_array_sizes);
      if (coordinate_array_sizes[0] != ref_coordinate_array_sizes[0] ||
          coordinate_array_sizes[1] != ref_coordinate_array_sizes[1])
         PUT_ERR("error in get_coordinate_array_sizes\n")
      if (get_data_size(points) != 9)
         PUT_ERR("error in get_data_size\n")
   }

   { // testing points that are defined in the cells of the base grid
      //---------------
      // setup
      //---------------
      double grid_coord_x[3] = {0,1,2};
      double grid_coord_y[3] = {0,1,2};
      double points_coord_x[2] = {0.5,1.5};
      double points_coord_y[2] = {0.5,1.5};
      unsigned num_cells[2] = {2,2};
      unsigned cyclic[2] = {0,0};
      struct grid reg_grid;
      struct points points;
      struct grid * point_grid;
      unsigned coordinate_array_sizes[2];
      unsigned ref_coordinate_array_sizes[2] = {2, 2};

      init_reg2d_grid(&reg_grid, grid_coord_x, grid_coord_y, num_cells, cyclic);

      //---------------
      // testing
      //---------------
      init_points(&points, &reg_grid, CELL, points_coord_x, points_coord_y);

      point_grid = get_point_grid(&points);

      if (get_num_grid_corners(*point_grid) != 4) PUT_ERR("error in get_num_grid_corners\n")
      if (get_num_grid_cells(*point_grid) != 1) PUT_ERR("error in get_num_grid_cells\n")
      if (get_num_grid_edges(point_grid) != 4) PUT_ERR("error in get_num_grid_edges\n")

      get_coordinate_array_sizes(reg_grid, CELL, coordinate_array_sizes);
      if (coordinate_array_sizes[0] != ref_coordinate_array_sizes[0] ||
          coordinate_array_sizes[1] != ref_coordinate_array_sizes[1])
         PUT_ERR("error in get_coordinate_array_sizes\n")
      if (get_data_size(points) != 4)
         PUT_ERR("error in get_data_size\n")
   }

   return TEST_EXIT_CODE;
}
