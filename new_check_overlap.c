#include <stdio.h>
#include "coupham.h"
#include "math.h"

static double const tol = 1.0e-12;

static int intersect (struct grid_cell const cell_a, unsigned edge_a,
                      struct grid_cell const cell_b, unsigned edge_b) {

   return 0;
}

static int inside (struct grid_cell const cell_a,
                   struct grid_cell const cell_b) {

   return 0;
}

static int exact (struct grid_cell const cell_a, 
                  struct grid_cell const cell_b) {

   unsigned i, j, n;

   n = 0;

   for (i = 0; i < cell_a.num_corners; ++i) {
      for (j = 0; j < cell_b.num_corners; ++j) {

         if (fabs(cell_a.coordinates_x[i] - cell_b.coordinates_x[j]) < tol &&
             fabs(cell_a.coordinates_y[i] - cell_b.coordinates_y[j]) < tol) {

            if (++n > 2) return 1;
            break;
         }
      }
   }

   return 0;
}

int new_check_overlap_cells (struct grid_cell const cell_a, 
                             struct grid_cell const cell_b) {

   unsigned i, j;

   // Test intersection of two edges
   for (i = 0; i < cell_a.num_corners; ++i) {
      for (j = 0; j < cell_b.num_corners; ++j) {
         if (intersect (cell_a, i, cell_b, j)) return 1;
      }
   }

   // Test whether one point is inside the cell
   if (inside (cell_a, cell_b)) return 1;

   // Test for exact matches
   if (exact (cell_a, cell_b)) return 1;

   return 0;
}