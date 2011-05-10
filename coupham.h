static double const common_grid_range[3][2] = {{-180,180},{-90,90},{0,0}};

struct point {
   double x, y;
};

struct line {
   struct point p1, p2;
};

// dependency list
struct dep_list {
   unsigned num_elements;
   unsigned * num_deps_per_element;
   unsigned * dependencies;
   unsigned * prescan; //exclusive prefix sum ([0]=0, [1]=num_dep[0], 
                       //                      [2]=num_dep[0]+num_dep[1], ...)
};

struct unstruct_grid {
   unsigned num_vertices, num_corners_per_cell, num_cells;
   unsigned * cell_vertices;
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