#include <stdlib.h>
#include <stdio.h>

#include "utils.h"
#include "grid.h"

#include "interpolation.h"

void gen_grid_2x2 (struct grid * grid, double offset[2]);
void test_interpolation_2x2_a (double * result);

int main (void) {

   struct grid src_grid, tgt_grid;
   double src_offset[2] = {0,0}, tgt_offset[2] = {0.5,0.5};

   unsigned tgt_to_src_corner[18] = {0,8,1,7,2,6,3,5,4,4,5,3,6,2,7,1,8,0};
   unsigned num_src_per_tgt[9] = {2,2,2,2,2,2,2,2,2};
   struct dep_list tgt_src_relation;

   struct interpolation interpolation;

   double src_points[9] = {0,1,2,3,4,5,6,7,8};
   double tgt_points[9];

   { // setting up some required data

      gen_grid_2x2 (&src_grid, src_offset);
      gen_grid_2x2 (&tgt_grid, tgt_offset);

      init_dep_list(&tgt_src_relation);
      set_dependencies(&tgt_src_relation, 9, num_src_per_tgt, tgt_to_src_corner);
   }

   init_interpolation (&interpolation, src_grid, tgt_grid,
                       *(struct const_dep_list *)&tgt_src_relation,
                       AVERAGE);

   do_interpolation (interpolation, src_points, tgt_points);

   test_interpolation_2x2_a(tgt_points);

   return (EXIT_SUCCESS);
}

void gen_grid_2x2 (struct grid * grid, double offset[2]) {

   unsigned i;
   double * x, * y;
   unsigned num_cells[2] = {2,2};
   unsigned cyclic[2] = {0,0};

   x = malloc (3 * sizeof (x[0]));
   y = malloc (3 * sizeof (y[0]));

   for (i = 0; i < 3; ++i) {

      x[i] = (double)i + offset[0];
      y[i] = (double)i + offset[1];
   }

   init_reg2d_grid(grid, x, y, num_cells, cyclic);
}

void test_interpolation_2x2_a (double * result) {

   unsigned i;

   for (i = 0; i < 9; ++i) {

      if (result[i] != 4)
         puts("error in do_interpolation (result)");
   }
}
