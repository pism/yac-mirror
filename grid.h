#ifndef GRID_H
#define GRID_H

#include "utils.h"

struct unstruct_grid {
   struct dep_list cell_to_vertex;
   unsigned num_vertices;

   // dependency list that contains for each corner the other corners that are connected via an edge
   // it only stores each edge once (for the point with the lowerest id)
   struct dep_list corner_to_corner;
   struct dep_list inv_corner_to_corner; // inverted version of corner_to_corner
};

// this is used for grids of type REG2D and CURVE2D
struct reg2d_grid {
   unsigned num_cells[2];
   unsigned cyclic[2];
};

// names for all available grid types
enum grid_type {
   UNDEFINED = 0,
   UNSTRUCT  = 1,
   REG2D     = 2,
   CURVE2D   = 3,
};

// possible status of definition 
enum status_type {
   UNDECLARED = 0,
   DECLARED   = 1,
};

// general grid struct
struct grid {

   // general grid data
   struct dep_list cell_to_neigh;
   enum grid_type type;
   enum status_type status;

   double * cell_corners_x, * cell_corners_y;

   unsigned num_points;
   double ** cell_points_x, ** cell_points_y;

   unsigned num_masks;
   int ** masks;

   // grid data depending on grid type
   union {
      struct unstruct_grid unstruct;
      struct reg2d_grid reg2d;
   } type_dep_data;
};

enum edge_type {
   GREAT_CIRCLE,
   LAT_CIRCLE,
};

struct grid_cell {
   double * coordinates_x, * coordinates_y;
   enum edge_type * edge_type;
   unsigned num_corners;
};

struct point {
   double lon, lat;
};

struct edge {
   struct point points[2];
   enum edge_type edge_type;
};

static double const common_grid_range[3][2] = {{-180,180},{-90,90},{0,0}};

// initialisation of grids

void init_undef_grid(struct grid * grid);

void init_unstruct_grid(struct grid * grid, double * coordinates_x, 
                        double * coordinates_y, unsigned num_vertices,
                        struct dep_list cell_to_vertex);

void init_reg2d_grid(struct grid * grid, double * coordinates_x, 
                     double * coordinates_y, unsigned const num_cells[2],
                     unsigned const cyclic[2]);

void init_curve2d_grid(struct grid * grid, double * coordinates_x, 
                       double * coordinates_y, unsigned const num_cells[2],
                       unsigned const cyclic[2]);

unsigned add_points_to_grid(struct grid * grid, double * coordinates_x, 
                            double * coordinates_y); // adds a new set of points to a grid and returns a mask id
unsigned add_mask_to_grid(struct grid * grid, int * mask); // adds a new mask to a grid and returns a mask id

// routine declaration

void init_grid_cell(struct grid_cell * cell); // initiates a grid_cell struct

void get_2d_grid_extent(struct grid const grid, double (* extent)[2]);
                                             // returns the extent of the grid

void get_grid_cell (struct grid const grid, unsigned cell_index, 
                    struct grid_cell * cell); // returns a grid cell

unsigned get_size_x_coords(struct grid const grid); // returns the size of the coordinates_x array
unsigned get_size_y_coords(struct grid const grid); // returns the size of the coordinates_y array

unsigned get_size_cell_grid_x_coords(struct grid const grid);
                                             // returns the size of the coordinates_x
                                             // array for the associated cell grid
                                             // (see generate_cell_grid)
unsigned get_size_cell_grid_y_coords(struct grid const grid);
                                             // returns the size of the coordinates_y
                                             // array for the associated cell grid
                                             // (see generate_cell_grid)

unsigned get_num_grid_cells (struct grid const grid); // returns the total number of
                                                      // grid cells in the given  grid
unsigned get_num_grid_corners (struct grid const grid); // returns the total number of
                                                        // corners in the grid
unsigned get_num_cell_corners (struct grid const grid, unsigned cell_index);
                                             // returns the number of corners
                                             // for the given cell index
unsigned get_num_grid_edges (struct grid * grid);
                                             // returns the total number of edges in the
                                             // grid
unsigned get_num_corner_edges (struct grid * grid, unsigned corner_index);
                                             // returns the number of edges in the grid
                                             // that are associated to the given corner

unsigned const * get_corner_edges (struct grid * grid, unsigned corner_index);
                                             // returns an array that contains the corner
                                             // indices that are connected to the given
                                             // corner by an edge

unsigned const * get_cell_corner_indices (struct grid const grid, unsigned cell_index);

unsigned const * get_cell_x_coords (struct grid const grid, unsigned cell_index);
                                             // returns an array that contains the indices
                                             // of the x coords of all corners of the
                                             // given cell (these are indices that can be
                                             // used to access the actual coordinates in
                                             // cell_corners_x, these are not the general
                                             // corner indices (see get_cell_corner_indices))
unsigned const * get_cell_y_coords (struct grid const grid, unsigned cell_index);
                                             // returns an array that contains the indices
                                             // of the y coords of all corners of the
                                             // given cell (these are indices that can be
                                             // used to access the actual coordinates in
                                             // cell_corners_y, these are not the general
                                             // corner indices (see get_cell_corner_indices))
unsigned get_corner_x_coord (struct grid const grid, unsigned corner_index);
                                             // returns the indices of the x coord
                                             // of the given corners (this index can be
                                             // used to access the coordinate information
                                             // in cell_corners_x)
unsigned get_corner_y_coord (struct grid const grid, unsigned corner_index);
                                             // returns the indices of the y coord
                                             // of the given corners (this index can be
                                             // used to access the coordinate information
                                             // in cell_corners_y)

struct const_dep_list get_cell_neigh_dep_list(struct grid * grid);
                                              // returns a cell to neighbours dependency
                                              // list

void copy_grid(struct grid source, struct grid * target);

void free_grid_cell(struct grid_cell * cell); // frees the memory allocated within the
                                              // given cell

unsigned cell_covers_pole (unsigned num_corners, double * const corners_lon, 
                                                 double * const corners_lat);

void get_boundary_corners (struct grid * grid, unsigned * bnd_corners,
                           unsigned * num_bnd_corners);
                                              // returns a list of indices with all boundary
                                              // corners and the number of these corners
                                              // (the array associated with bnd_corners
                                              // must be at least as big as the total
                                              // number of corners in the grid, the bnd
                                              // corner indices will be stored in the
                                              // first num_bnd_corners elements of this
                                              // array)

void generate_cell_grid(struct grid * grid, double * coordinates_x, 
                        double * coordinates_y, struct grid * cell_grid);
                                              // generates a grid that contains a corner
                                              // for every cell of the original grid, these
                                              // corners are ordered in the same order as the
                                              // cells of the original grid
#endif // GRID_H
