#ifndef GEOMETRY_H
#define GEOMETRY_H

/** \file geometry.h
  * \brief Structs and interfaces for investigating the geometry and relations of cells
  *
  *        The functions are used to determine relations between
  *        source and target cells. Complete cells are constructed
  *        on the sphere by connecting cell vertices along either
  *        great circles (along the orthodrome) or directly (along
  *        the loxodrome).  
 **/

#include "grid.h"

struct line {
   struct {
      double x;
      double y;
   } p1, p2;
};

/**
 * defines a spherical cap, which is used as a convex hull to describe the extents of subdomain
 */
struct bounding_circle {

   //! the middle point of the spherical cap in spherical coordinates (in rad)
   double base_point[2];
   //! the middle point of the spherical cap in cartesian coordinates (is a unit vector)
   double base_vector[3];
   //! angle beteen the highest point an the boundary of the spherical cap
   double inc_angle; // height >= pi -> everything
};

/** \example test_overlap.c
 * This contains examples on how to use check_overlap.
 */

/**
 * checks whether two cells overlap
 * @param[in] n_corners_src number of corners of the source cell
 * @param[in] src boundary edges of the source cell
 * @param[in] n_corners_tgt number of corners of the target cell
 * @param[in] tgt boundary edges of the source cell
 * @return 0 if the src and tgt cell do not overlap
 * @see new_check_overlap_cells
 */
int check_overlap (int n_corners_src, struct line * const src, 
                   int n_corners_tgt, struct line * const tgt);

/**
 * checks whether two cells overlap
 * @param[in] cell_a
 * @param[in] cell_b
 * @return 0 if both cells do not overlap
 * @see new_check_overlap_cells
 */
int check_overlap_cells (struct grid_cell const cell_a, 
                         struct grid_cell const cell_b);

/** \example test_new_check_overlap.c
 * This contains examples on how to use new_check_overlap_cells.
 */

/**
 * checks whether two cells overlap \n
 * in contrast to \ref check_overlap and \ref check_overlap_cells this routine uses a different algorithm that differentiates between different edge types (circle of longitue, circle of latitude, and great circle) \n
 * in addition it is less susceptible to problems in the pole regions
 * @param[in] cell_a
 * @param[in] cell_b
 * @return 0 if both cells do not overlap
 * @see check_overlap
 * @see check_overlap_cells
 */
int new_check_overlap_cells (struct grid_cell const cell_a, 
                             struct grid_cell const cell_b);

/** \example test_point_in_cell.c
 * This contains examples on how to use point_in_cell.
 */

/**
 * checks whether a given point is within a given cell \n
 * uses same algorithms as check_overlap and check_overlap_cells
 * @param[in] point
 * @param[in] cell
 * @return 0 if the point is not in the cell
 */
int point_in_cell (struct point point, struct grid_cell cell);

/** \example test_point_in_cell.c
 * This contains examples on how to use new_point_in_cell.
 */

/**
 * checks whether a given point is within a given cell \n
 * in contrast to \ref point_in_cell this routine uses a different algorithm that differentiates between different edge types (circle of longitue, circle of latitude, and great circle) \n
 * in addition it is less susceptible to problems in the pole regions
 * @param[in] point
 * @param[in] cell
 * @return 0 if the point is not in the cell
 */
int new_point_in_cell (struct point point, struct grid_cell cell);

/**
 * computes the angle between two longitue coordinates (in rad) \n
 * takes into account that longitue have a periode of 2 pi
 * @param[in] a_lon
 * @param[in] b_lon
 * @return angle between both coordinates (in rad)
 */
double get_angle_rad(double a_lon, double b_lon);

/**
 * computes the angle between two longitue coordinates (in deg) \n
 * takes into account that longitue have a periode of 360 degree
 * @param[in] a_lon
 * @param[in] b_lon
 * @return angle between both coordinates (in deg)
 */
double get_angle_deg(double a_lon, double b_lon);

/** \example test_find_overlap.c
 * This contains an example on how to use find_overlapping_cells.
 */

/**
 * searches for overlapping cells between grids \n
 * the user needs to provide a dependency list containing an initial search result that is used as a starting point, which is then refined
 * @param[in] src_grid source %grid
 * @param[in] tgt_grid target %grid
 * @param[in] initial_src_to_tgt_dep dependency list containing for each source cell a list of target cell that might overlap
 * @param[out] src_to_tgt_dep dependency list containing the result of the search
 */
void find_overlapping_cells (struct grid const src_grid, struct grid const tgt_grid,
                             struct const_dep_list initial_src_to_tgt_dep, 
                             struct dep_list * src_to_tgt_dep);

/** \example test_gcxgc.c
 * This contains examples on how to use gcxgc.
 */

/**
 * computes the intersection points of two great circles \n
 * based on http://www.geoclub.de/viewtopic.php?f=54&t=29689
 * @param[in] edge_a edge defining a great circle
 * @param[in] edge_b edge defining a great circle
 * @param[out] p intersection point
 * @param[out] q intersection point
 * @return  0 if the intersection points are neither on edge a or b \n
 *         -1 if the great circles are identically (p, q will not be set in this case) \n
 *          1st bit will be set if p is on edge a \n
 *          2nd bit will be set if q is on edge a \n
 *          3rd bit will be set if p is on edge b \n
 *          4th bit will be set if q is on edge b
 *
 * \remark the user can provide NULL for p and/or q in that case the intersection points will not be returned
 */
int gcxgc (struct edge edge_a, struct edge edge_b,
           struct point * p, struct point * q);

/** \example test_gcxlatc.c
 * This contains examples on 
 */

/**
 * compute the intersection points of a great circles
 * and a circle of latitude \n
 * based on http://geospatialmethods.org/spheres/GCIntersect.html
 * @param[in] edge_a edge defining a greate circle
 * @param[in] edge_b edge defining a circle of latitude
 * @param[out] p intersection point
 * @param[out] q intersection point
 * @return  0 if the intersection points are neither on edge a or b \n
 *         -1 if the two circles do not intersect \n
 *          1st bit will be set if p is on edge a \n
 *          2nd bit will be set if q is on edge a \n
 *          3rd bit will be set if p is on edge b \n
 *          4th bit will be set if q is on edge b
 *
 * \remark the user can provide NULL for p and/or q in that case the intersection points will not be returned
 */
int gcxlatc (struct edge edge_a, struct edge edge_b,
             struct point * p, struct point * q);


/**
 * gets the bounding circle for a grid cell
 * @param[in] cell grid cell
 * @param[out] bnd_circle bounding circle of the grid cell
 */
void get_cell_bounding_circle(struct grid_cell cell,
                              struct bounding_circle * bnd_circle);

/** \example test_bnd_circle.c
 * These are some examples on how to use \ref get_grid_bounding_circle.
 */

/**
 * gets a bounding circle for a grid
 * @param[in] grid
 * @param[out] bnd_circle bounding circle of the grid
 */
void get_grid_bounding_circle(struct grid grid,
                              struct bounding_circle * bnd_circle);

/**
 * gets all cells of a grid that have an overlap with the area defined by the given bounding circle
 * @param[in] grid
 * @param[in] extent bounding circle defining an area agains which all cells of the grid are going to checked
 * @param[in,out] matching_cells array containing the matching cells (if required the array will be reallocated)
 * @param[in,out] curr_matching_cells_array_size size of matching_cells array (if the matching_cells array is reallocated the size will be updated as well)
 * @param[in,out] local_ids local ids of the matching cells (if required the array will be reallocated)
 * @param[in,out] curr_local_ids_array_size size of matching_cells array (if the local_ids array is reallocated the size will be updated as well)
 * @param[out] num_matching_cells number of matching cells
 * @param[in] offset number of cells/local ids already in the matching_cells and local_ids array (these will not be overwritten)
 *
 * \remark *matching_cells == NULL and *curr_matching_cells_array_size == 0 are valid input values
 * \remark *local_ids == NULL and *curr_local_ids_array_size == 0 are valid input values
 * \remark if matching_cells == NULL or local_ids == NULL the respective data is not returned by this routine
 */
void get_matching_grid_cells(struct grid * grid, struct bounding_circle extent,
                             struct grid_cell ** matching_cells,
                             unsigned * curr_matching_cells_array_size,
                             unsigned ** local_ids, unsigned * curr_local_ids_array_size,
                             unsigned * num_matching_cells, unsigned offset);

/**
 * checks whether two extents overlap
 * @param[in] extent_a bounding circle
 * @param[in] extent_b bounding circle
 * @return 0 if the bounding circles do not overlap
 */
unsigned extents_overlap(struct bounding_circle * extent_a,
                         struct bounding_circle * extent_b);

/**
 * checks whether a point is within a bounding circle
 * param[in] point point to be checked (coordinates in degree)
 * param[in] bnd_circle bounding circle
 * @return 0 if point is not within the bounding circle
 */
unsigned point_in_bounding_circle(struct point point,
                                  struct bounding_circle * bnd_circle);
#endif // GEOMETRY_H
