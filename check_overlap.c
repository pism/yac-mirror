#include <stdio.h>
#include "coupham.h"
#include "math.h"

#define MIN(X,Y) ((X) < (Y) ? (X) : (Y))
#define MAX(X,Y) ((X) < (Y) ? (Y) : (X))

void shift_into_common_range(double ref_point, struct line * const tgt, 
                             struct line * shifted_tgt, int n_corners);

int intersect (struct line const A, struct line const B);

int inside (int n_corners_a, struct line * const A, 
            int n_corners_b, struct line * const B);

int exact (int n_corners_a, struct line * const A, 
           int n_corners_b, struct line * const B);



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