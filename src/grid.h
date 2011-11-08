#ifndef GRID_H
#define GRID_H

#include "utils.h"

enum edge_type {
   GREAT_CIRCLE = 0,
   LAT_CIRCLE   = 1,
   LON_CIRCLE   = 2,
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
   enum status_type status;

   double * cell_corners_x, * cell_corners_y;

   void * child_callback;
   void * child_data;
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

struct child_grid_data {

   void (*copy_grid)(struct grid const, struct grid *);
   void (*get_2d_grid_extent)(struct grid *, double (* extent)[2]);
   void (*get_grid_cell) (struct grid const, unsigned, struct grid_cell *);
   unsigned (*get_size_x_coords)(struct grid const);
   unsigned (*get_size_y_coords)(struct grid const);
   unsigned (*get_size_cell_grid_x_coords)(struct grid const);
   unsigned (*get_size_cell_grid_y_coords)(struct grid const);
   unsigned (*get_num_grid_cells)(struct grid const);
   unsigned (*get_num_grid_corners)(struct grid const);
   unsigned (*get_num_cell_corners)(struct grid const, unsigned);
   unsigned (*get_num_grid_edges)(struct grid *);
   unsigned (*get_num_corner_edges)(struct grid *, unsigned);
   unsigned const * (*get_corner_edges)(struct grid *, unsigned);
   unsigned const * (*get_cell_edge_indices)(struct grid *, unsigned);
   enum edge_type (*get_edge_type)(struct grid const, unsigned);
   unsigned const * (*get_cell_corner_indices)(struct grid const, unsigned);
   unsigned const * (*get_cell_x_coords) (struct grid const, unsigned);
   unsigned const * (*get_cell_y_coords) (struct grid const, unsigned);
   unsigned (*get_corner_x_coord) (struct grid const, unsigned);
   unsigned (*get_corner_y_coord) (struct grid const, unsigned);
   struct const_dep_list (*get_cell_neigh_dep_list)(struct grid *);
   void (*get_boundary_corners) (struct grid *, unsigned *, unsigned *);
   void (*generate_cell_grid)(struct grid *, double *, double *, struct grid *);
   void (*generate_subgrid)(struct grid *, unsigned *, unsigned, struct grid *,
                            unsigned *, unsigned *);
   void (*pack_grid)(struct grid const, double **, unsigned, unsigned *, unsigned *,
                     unsigned **, unsigned, unsigned *, unsigned *);
   void (*free_grid)(struct grid *);
};

static double const common_grid_range[3][2] = {{-180,180},{-90,90},{0,0}};

// initialisation of an undeclared grids

void init_grid(struct grid * grid);

void init_packed_cell_grid(struct grid * grid, double * dble_buf,
                           unsigned * uint_buf, unsigned num_cells);
// routine declaration

void init_grid_cell(struct grid_cell * cell); // initiates a grid_cell struct

void get_2d_grid_extent(struct grid * grid, double (* extent)[2]);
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
unsigned get_num_cell_edges (struct grid const grid, unsigned cell_index);
                                             // returns the number of edges
                                             // for the given cell index

unsigned const * get_corner_edges (struct grid * grid, unsigned corner_index);
                                             // returns an array that contains the corner
                                             // indices that are connected to the given
                                             // corner by an edge
unsigned const * get_cell_edge_indices (struct grid * grid, unsigned cell_index);
                                             // returns an array that contains the edge
                                             // indices for the given cell index
enum edge_type get_edge_type(struct grid const grid, unsigned edge_index);
                                             // return the type for a given edge index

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

void copy_grid(struct grid const source, struct grid * target);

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

void pack_grid_cell(struct grid_cell cell, double ** dble_buf,
                    unsigned dble_buf_offset, unsigned * dble_buf_data_size,
                    unsigned * dble_buf_size, unsigned ** uint_buf,
                    unsigned uint_buf_offset, unsigned * uint_buf_data_size,
                    unsigned * uint_buf_size);

void unpack_grid_cell(struct grid_cell * cell, double * dble_buf,
                      unsigned * dble_buf_data_size, unsigned * uint_buf,
                      unsigned * uint_buf_data_size);

void generate_subgrid(struct grid * grid, unsigned * selected_local_cell_ids,
                      unsigned num_local_cells, struct grid * subgrid,
                      unsigned ** local_cell_ids, unsigned ** local_corner_ids,
                      unsigned ** local_edge_ids);
                                              // generate a grid that contains the
                                              // selected cells from the original grid.
                                              // (it may contain more cells)
                                              // the routine returns the local ids of
                                              // the cells, corners and edges that are
                                              // part of the new grid

void pack_grid(struct grid const grid, double ** dble_buf,
               unsigned dble_buf_offset, unsigned * dble_buf_data_size,
               unsigned * dble_buf_size, unsigned ** uint_buf,
               unsigned uint_buf_offset, unsigned * uint_buf_data_size,
               unsigned * uint_buf_size);

void unpack_grid(struct grid * grid, double * dble_buf, unsigned * dble_buf_data_size,
                 unsigned * uint_buf, unsigned * uint_buf_data_size);

void free_grid(struct grid * grid);

#endif // GRID_H
