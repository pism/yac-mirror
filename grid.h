#include "utils.h"

struct unstruct_grid {
   struct dep_list cell_to_vertex;
   unsigned num_vertices;
};

struct reg2d_grid {
   unsigned num_cells[2];
   unsigned cyclic[2];
};

// names for all available grid types
enum grid_type {
   UNSTRUCT,
   REG2D,
};

// general grid struct
struct grid {

   // general grid data
   struct dep_list cell_to_neigh;
   enum grid_type type;
   double * coordinates_x, * coordinates_y;

   // grid data depending on grid type
   union {
      struct unstruct_grid unstruct;
      struct reg2d_grid reg2d;
   } type_dep_data;
};

struct grid_cell {
   double * coordinates_x, * coordinates_y; 
   unsigned num_corners;
};

static double const common_grid_range[3][2] = {{-180,180},{-90,90},{0,0}};

void init_unstruct_grid(struct grid * grid, double * coordinates_x, 
                        double * coordinates_y, unsigned num_vertices,
                        struct dep_list cell_to_vertex);

void init_reg2d_grid(struct grid * grid, double * coordinates_x, 
                     double * coordinates_y, unsigned const num_cells[2],
                     unsigned const cyclic[2]);

// routine declaration
void init_grid_cell(struct grid_cell * cell); // initiates a grid_cell struct

void get_grid_cell (struct grid const grid, unsigned cell_index, 
                    struct grid_cell * cell); // returns a grid cell

unsigned get_num_grid_cells (struct grid const grid); // returns the total number of
                                                      // grid cells in the given  grid
unsigned get_num_grid_corners (struct grid const grid); // returns the total number of
                                                        // corners in the grid
struct const_dep_list get_cell_neigh_dep_list(struct grid const grid);
                                              // returns a cell to neighbours dependency
                                              // list