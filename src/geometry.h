#ifndef GEOMETRY_H
#define GEOMETRY_H

#include "grid.h"

struct line {
   struct {
      double x, y;
   } p1, p2;
};

struct bounding_circle {

   double base_point[2]; // lon, lat in rad
   double base_vector[3]; // unite vector
   double inc_angle; // height >= pi -> everything
};

int check_overlap (int n_corners_src, struct line * const src, 
                   int n_corners_tgt, struct line * const tgt);

int check_overlap_cells (struct grid_cell const cell_a, 
                         struct grid_cell const cell_b);
int new_check_overlap_cells (struct grid_cell const cell_a, 
                             struct grid_cell const cell_b);
int point_in_cell (struct point point, struct grid_cell cell);

double get_angle_rad(double a_lon, double b_lon);
double get_angle_deg(double a_lon, double b_lon);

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


void get_grid_bounding_circle(struct grid grid,
                              struct bounding_circle * bnd_circle);

void get_matching_grid_cells(struct grid * grid, struct bounding_circle extent,
                             struct grid_cell ** matching_cells,
                             unsigned * curr_matching_cells_array_size,
                             unsigned ** local_ids, unsigned * curr_local_ids_array_size,
                             unsigned * num_matching_cells, unsigned offset);

unsigned extents_overlap(struct bounding_circle * extent_a,
                         struct bounding_circle * extent_b);
#endif // GEOMETRY_H
