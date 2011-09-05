#include "utils.h"
#include "grid.h"
#include "component.h"

struct line {
   struct {
      double x, y;
   } p1, p2;
};

void bisection_search (double const * data, unsigned data_length,
                       double const * axis_data, unsigned axis_length,
                       int * position, int * found);

void bisection_search_int (int const * data, unsigned data_length,
			   int const * axis_data, unsigned axis_length,
			   int * position, int * found);

void location (int const * data, unsigned data_length,
	       int const * axis_data, unsigned axis_length,
	       int * position, int * found);

int check_overlap (int n_corners_src, struct line * const src, 
                   int n_corners_tgt, struct line * const tgt);

int check_overlap_cells (struct grid_cell const cell_a, 
                         struct grid_cell const cell_b);
int new_check_overlap_cells (struct grid_cell const cell_a, 
                             struct grid_cell const cell_b);
int point_in_cell (struct point point, struct grid_cell cell);

unsigned search_init (struct grid grid_data);

void do_cell_search (struct grid const grid_data, unsigned const search_id, 
                     struct dep_list * tgt_to_src_cells);
                           // determines for every target cell all overlapping source
                           // cells
                           // returns a dependency list that contains the
                           // respective cell indices (usefull for conservative remapping)
void do_point_search_c (struct grid const grid_data, unsigned const search_id, 
                        struct dep_list * tgt_to_src_cells);
                           // searches for every target corner the source cell into
                           // which the point falls
                           // returns a dependency list that contains for every target
                           // corner the respective source cell index
void do_point_search_p (struct grid const grid_data, unsigned const search_id, 
                        struct dep_list * target_to_src_points);
                           // searches for every target corner the source cell into
                           // which the point falls
                           // returns a dependency list that contains for every target
                           // corner the indices of the corners of the respective source
                           // cell

void free_search(unsigned search_id);

void find_overlapping_cells (struct grid const src_grid, struct grid const tgt_grid,
                             struct const_dep_list initial_src_to_tgt_dep, 
                             struct dep_list * src_to_tgt_dep);

// compute the intersection points of two great circles
// if p and q are != NULL they contain the intersection points
// the return value is : 0 if the intersection points are neither on edge a or b
//                      -1 if the great circles are identically
//                         (p, q will not be set in this case)
//                       1st bit will be set if p is on edge a
//                       2nd bit will be set if q is on edge a
//                       3rd bit will be set if p is on edge b
//                       4th bit will be set if q is on edge b
// based on http://www.geoclub.de/viewtopic.php?f=54&t=29689
int gcxgc (struct edge edge_a, struct edge edge_b,
           struct point * p, struct point * q);

// compute the intersection points of a great circles (defined by edge a)
// and a circle of latitude (defined by edge b)
// if p and q are != NULL they contain the intersection points
// the return value is : 0 if the intersection points are neither on edge a or b
//                      -1 if the two circles do not intersect
//                       1st bit will be set if p is on edge a
//                       2nd bit will be set if q is on edge a
//                       3rd bit will be set if p is on edge b
//                       4th bit will be set if q is on edge b
// based on http://www.rainerstumpe.de/HTML/kurse3.html
// and http://www.naviuser.at/forum/showpost.php?p=2107&postcount=1
int gcxlatc (struct edge edge_a, struct edge edge_b,
             struct point * p, struct point * q);

