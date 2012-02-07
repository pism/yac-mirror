#include <stdio.h>
#include "search.h"
#include "math.h"
#include "utils.h"

/** \file check_overlap.c
  * \brief Set of functions to determine an overlap between any two cells 
  *
  * based on the assumption that longitudes and latitudes can be treated 
  * as cartesian coordinates.
  * - intersect = 1, if two cells intersect each other
  * - inside = 1, if one cell is completely covered be another cell
  * - exact = 1, if two cells are identical
  *
  * If any of these functions returns 1, the overlapping flag is set. There is
  * no distiction made later which of the above is true for any pair of cells.
  *
 **/


/** \brief Shift coordinates into a common longitudinal range (e.g. 0 to 360 or -180 to 180)
  *
 **/
void shift_into_common_range(double ref_point, struct line * const tgt, 
                             struct line * shifted_tgt, int n_corners);

/** \brief Test whether two cells intersect each other
  *
 **/
int intersect (struct line const A, struct line const B);

/** \brief Test whether one cell is located completely inside the other and vice versa
  *
 **/
int inside (int n_corners_a, struct line * const A, 
            int n_corners_b, struct line * const B);

/** \brief Test whether two cells are identical
  *
 **/
int exact (int n_corners_a, struct line * const A, 
           int n_corners_b, struct line * const B);


/** \brief Preparation for check_overlap
  *
  * Fill line structs that are required by check_overlap
  * and test the overlap.
  *
 **/
int check_overlap_cells (struct grid_cell const cell_a, 
                         struct grid_cell const cell_b) {

   struct line lines_a[cell_a.num_corners];
   struct line lines_b[cell_b.num_corners];

   unsigned i;

   lines_a[0].p1.x = cell_a.coordinates_x[cell_a.num_corners-1];
   lines_a[0].p1.y = cell_a.coordinates_y[cell_a.num_corners-1];

   lines_a[0].p2.x = cell_a.coordinates_x[0];
   lines_a[0].p2.y = cell_a.coordinates_y[0];

   for (i = 1; i < cell_a.num_corners; ++i) {
      lines_a[i].p1.x = cell_a.coordinates_x[i-1];
      lines_a[i].p1.y = cell_a.coordinates_y[i-1];

      lines_a[i].p2.x = cell_a.coordinates_x[i];
      lines_a[i].p2.y = cell_a.coordinates_y[i];
   }

   lines_b[0].p1.x = cell_b.coordinates_x[cell_b.num_corners-1];
   lines_b[0].p1.y = cell_b.coordinates_y[cell_b.num_corners-1];

   lines_b[0].p2.x = cell_b.coordinates_x[0];
   lines_b[0].p2.y = cell_b.coordinates_y[0];

   for (i = 1; i < cell_b.num_corners; ++i) {
      lines_b[i].p1.x = cell_b.coordinates_x[i-1];
      lines_b[i].p1.y = cell_b.coordinates_y[i-1];

      lines_b[i].p2.x = cell_b.coordinates_x[i];
      lines_b[i].p2.y = cell_b.coordinates_y[i];
   }

   return check_overlap(cell_a.num_corners, lines_a,
                        cell_b.num_corners, lines_b);
}

/** \brief Check for overlap
  *
  * Coordinates are shifted into a common longitudinal data range if required
  * (e.g. between 0 and 360 deg). Cells are then compared whether they \ref intersect,
  * whether one is completely \ref inside the other, or whether they are identical (\ref exact).
  *
 **/

int check_overlap (int n_corners_src, struct line * const src, 
                   int n_corners_tgt, struct line * const tgt) {

   struct line shifted_tgt[n_corners_tgt];

   int i, j;

   // Initialisation
   shift_into_common_range(src[0].p1.x, tgt, shifted_tgt, n_corners_tgt);

   // Test intersection of two edges
   for (i = 0; i < n_corners_tgt; ++i) {
      for (j = 0; j < n_corners_src; ++j) {
         if (intersect (src[j], shifted_tgt[i])) return 1;
      }
   }

   // Test whether one point is inside the cell
   if (inside (n_corners_src, src, n_corners_tgt, shifted_tgt)) return 1;

   // Test for exact matches
   if (exact (n_corners_src, src, n_corners_tgt, shifted_tgt)) return 1;

   return 0;
}

void shift_into_common_range(double ref_point, struct line * const tgt, 
                             struct line * shifted_tgt, int n_corners) {

   double shift;
   double const grid_range = common_grid_range[0][1] - common_grid_range[0][0];

   int i;

   shift = (int)((ref_point - tgt[0].p1.x + 
           ((ref_point > tgt[0].p1.x)?grid_range:-grid_range)/2)/grid_range)*grid_range;

   for (i = 0; i < n_corners; ++i) {

      shifted_tgt[i].p1.x = tgt[i].p1.x + shift;
      shifted_tgt[i].p1.y = tgt[i].p1.y;
      shifted_tgt[i].p2.x = tgt[i].p2.x + shift;
      shifted_tgt[i].p2.y = tgt[i].p2.y;

      while (tgt[i].p1.x - tgt[i].p2.x >  grid_range*0.5) tgt[i].p2.x += grid_range;
      while (tgt[i].p1.x - tgt[i].p2.x < -grid_range*0.5) tgt[i].p2.x -= grid_range;
   }
}

int intersect (struct line const A, struct line const B) {

   double determinant, numer1, numer2;

   determinant = ( B.p2.y - B.p1.y ) * ( A.p2.x - A.p1.x ) -
                 ( B.p2.x - B.p1.x ) * ( A.p2.y - A.p1.y );
  
   if ( fabs(determinant) < 1.0e-12 ) return 0; // lines are parallel
  
   numer1 = (B.p2.x - B.p1.x) * (A.p1.y - B.p1.y) -
            (B.p2.y - B.p1.y) * (A.p1.x - B.p1.x);
  
   numer2 = (A.p2.x - A.p1.x) * (A.p1.y - B.p1.y) -
            (A.p2.y - A.p1.y) * (A.p1.x - B.p1.x);
  
   if ( ( numer1/determinant >= 0.0 && numer1/determinant <= 1.0 ) &&
        ( numer2/determinant >= 0.0 && numer2/determinant <= 1.0 ) )
      return 1;
   else
      return 0;
}

/** \brief Test whether one cell is located completely inside the other
  *
 **/
int inside_ (int n_corners_a, struct line * const A, 
             int n_corners_b, struct line * const B) {

   double nominator, denominator, xinters;
  
   int i, k, counter;

   for (k = 0; k < n_corners_a; ++k) {
  
      counter = 0;
  
      for (i = 0; i < n_corners_b; ++i) {
         if ( A[k].p1.y > MIN(B[i].p1.y , B[i].p2.y) ) {
            if ( A[k].p1.y <= MAX(B[i].p1.y , B[i].p2.y) ) {
               if ( A[k].p1.x <= MAX(B[i].p1.x , B[i].p2.x) ) { 
                  if ( B[i].p1.y != B[i].p2.y ) {
                     nominator   = (A[k].p1.y-B[i].p1.y) * (B[i].p2.x-B[i].p1.x);
                     denominator = (B[i].p2.y-B[i].p1.y);
                     xinters     = nominator / denominator + B[i].p1.x;
                     if ( B[i].p1.x == B[i].p2.x || A[k].p1.x <= xinters )
                        counter = counter + 1;
                  }
               }
            }
         }
      }

      if (counter & 1) return 1;
   }
   return 0;
}

int inside (int n_corners_a, struct line * const A, 
            int n_corners_b, struct line * const B) {

   if (inside_(n_corners_a, A, n_corners_b, B)) return 1;

   return inside_(n_corners_b, B, n_corners_a, A);
}

// MoHa: I only have a general idea how this algorithm works. I hope that
//       I copied it correctly from the routine inside_.

/** \brief Checks whether a given point is within a given cell 
  * @param[in] point
  * @param[in] cell
  * @return returns 0 in case the point is not withing the cell
  *
  * \remark this routine assumes that the coordinates are points in a 2d cartesian grid space, this can lead to problems in the pole areas
 **/
int point_in_cell (struct point point, struct grid_cell cell) {

   double nominator, denominator, xinters;

   int i, counter;

   counter = 0;

   for (i = 0; i < cell.num_corners-1; ++i) {

      if (( point.lat >  MIN(cell.coordinates_y[i] , cell.coordinates_y[i+1]) ) &&
          ( point.lat <= MAX(cell.coordinates_y[i] , cell.coordinates_y[i+1]) ) &&
          ( point.lon <= MAX(cell.coordinates_x[i] , cell.coordinates_x[i+1]) )) { 

         if (point.lon == cell.coordinates_x[i] &&
               cell.coordinates_x[i] == cell.coordinates_x[i+1])
            return 1 == 1;

         if ( cell.coordinates_y[i] != cell.coordinates_y[i+1] ) {

            nominator   = (point.lat-cell.coordinates_y[i]) *
                          (cell.coordinates_x[i+1]-cell.coordinates_x[i]);
            denominator = (cell.coordinates_y[i+1]-cell.coordinates_y[i]);
            xinters     = nominator / denominator + cell.coordinates_x[i];

            if ( cell.coordinates_x[i] == cell.coordinates_x[i+1] ||
                 point.lon <= xinters )
               counter = counter + 1;
         }
      }
   }

   i = cell.num_corners-1;

   if (( point.lat >  MIN(cell.coordinates_y[i] , cell.coordinates_y[0]) ) &&
       ( point.lat <= MAX(cell.coordinates_y[i] , cell.coordinates_y[0]) ) &&
       ( point.lon <= MAX(cell.coordinates_x[i] , cell.coordinates_x[0]) )) { 

      if (point.lon == cell.coordinates_x[i] &&
            cell.coordinates_x[i] == cell.coordinates_x[0])
         return 1 == 1;
      if ( cell.coordinates_y[i] != cell.coordinates_y[0] ) {

         nominator   = (point.lat-cell.coordinates_y[i]) *
                       (cell.coordinates_x[0]-cell.coordinates_x[i]);
         denominator = (cell.coordinates_y[0]-cell.coordinates_y[i]);
         xinters     = nominator / denominator + cell.coordinates_x[i];

         if ( cell.coordinates_x[i] == cell.coordinates_x[0] ||
              point.lon <= xinters )
            counter = counter + 1;
      }
   }

   return counter & 1;
}

int exact ( int n_corners_a, struct line * const A, 
            int n_corners_b, struct line * const B ) {

   double const tol = 1.0e-12;
   
   int k, i, n;

   n = 0;
   for (k = 0; k < n_corners_a; ++k) {
      for (i = 0; i < n_corners_b; ++i) {
         if ( fabs(A[k].p1.x - B[i].p1.x) < tol &&
              fabs(A[k].p1.y - B[i].p1.y) < tol ) {
            n = n + 1;
            break;
         }
      }
   }
   return n > 2;
}
