#include "utils.h"
#include "grid.h"

struct point {
   double x, y;
};

struct line {
   struct point p1, p2;
};

void bisection_search (double const * data, unsigned data_length,
                       double const * axis_data, unsigned axis_length,
                       int * position, int * found);

int check_overlap (int n_corners_src, struct line * const src, 
                   int n_corners_tgt, struct line * const tgt);

int check_overlap_cells (struct grid_cell const cell_a, 
                         struct grid_cell const cell_b);

unsigned search_init (struct unstruct_grid grid_data);

void do_search (struct unstruct_grid const grid_data, unsigned const search_id, 
                struct dep_list * deps);

unsigned cell_covers_pole (unsigned num_corners, double * const corners_lon, 
                                                 double * const corners_lat);

void find_overlapping_cells (void * const src_grid, enum grid_type src_grid_type, 
                             void * const tgt_grid, enum grid_type tgt_grid_type,
                             struct dep_list initial_src_to_tgt_dep, 
                             struct dep_list * src_to_tgt_dep);