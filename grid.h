#include "utils.h"

struct unstruct_grid {
   struct dep_list cell_to_vertex;
   unsigned num_vertices;
   double * vertex_coordinates_x, * vertex_coordinates_y;
};

struct reg2d_grid {
   unsigned num_cells[2];
   double * coordinates_x, * coordinates_y;
   unsigned cyclic[2];
};

enum grid_type {
   UNSTRUCT,
   REG2D,
};

struct grid_cell {
   double * coordinates_x, * coordinates_y; 
   unsigned num_corners;
};

static double const common_grid_range[3][2] = {{-180,180},{-90,90},{0,0}};

// routine declaration
void init_grid_cell(struct grid_cell * cell); // initiates a grid_cell struct

void get_grid_cell (void * const grid, enum grid_type type,
                    unsigned cell_index, struct grid_cell * cell); // returns a grid cell

unsigned get_num_grid_cells (void * const grid, enum grid_type type); // returns the total
                                                                      // number of grid
                                                                      // cells in the given
                                                                      // grid
