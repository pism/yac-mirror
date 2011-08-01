#include <stdlib.h>
#include <stdio.h>
#include <math.h>

#include "coupham.h"

#include "utils.h"
#include "grid.h"

#include "interpolation.h"

void gen_grid_2x2 (struct grid * grid, double offset[2]);
void test_interpolation_2x2_avg_a (double * result);
void test_interpolation_2x2_avg_b (double * result);
void test_interpolation_2x2_wavg_b (double * result);
void test_interpolation_3x3_clear_tgt (double * result);
void test_interpolation_3x3_clear_src (double * result);
int callback_function(void * user_data, double ** dummy1, double * dummy2);

int main (void) {

   struct grid src_grid, tgt_grid;
   double src_offset[2] = {0,0}, tgt_offset[2] = {0.5,0.5};

   struct interpolation interpolation_copy;

   unsigned i;

   gen_grid_2x2 (&src_grid, src_offset);
   gen_grid_2x2 (&tgt_grid, tgt_offset);

   { // a simple test in which the interpolation result for all target points is supposed to be 4
      unsigned tgt_to_src_corner[18] = {0,8,1,7,2,6,3,5,4,4,5,3,6,2,7,1,8,0};
      unsigned num_src_per_tgt[9] = {2,2,2,2,2,2,2,2,2};
      struct dep_list tgt_src_relation;

      struct interpolation interpolation;

      double src_points[9] = {0,1,2,3,4,5,6,7,8};
      double * p_src_points = src_points;
      double tgt_points[9];

      { // setting up some required data

         init_dep_list(&tgt_src_relation);
         set_dependencies(&tgt_src_relation, 9, num_src_per_tgt, tgt_to_src_corner);
      }

      init_interpolation_g (&interpolation, src_grid, tgt_grid,
                            *(struct const_dep_list *)&tgt_src_relation,
                            AVERAGE);

      for (i = 0; i < 9; ++i) tgt_points[i] = -1;

      do_interpolation (interpolation, &p_src_points, tgt_points);
      test_interpolation_2x2_avg_a(tgt_points);

      for (i = 0; i < 9; ++i) tgt_points[i] = -1;

      copy_interpolation(interpolation, &interpolation_copy);
      do_interpolation (interpolation_copy, &p_src_points, tgt_points);
      test_interpolation_2x2_avg_a(tgt_points);
      free_interpolation(&interpolation_copy);
   }

   { // a test which uses the results of a point search (not all points are interpolated)

      struct dep_list tgt_corner_to_src_cell;

      // get for each target point the matching source cell
      do_point_search_p(tgt_grid, search_init(&src_grid), &tgt_corner_to_src_cell);

      struct interpolation avg_interpolation;

      double src_points[9] = {0,1,2,3,4,5,6,7,8};
      double * p_src_points = src_points;
      double tgt_points[9] = {-1,-1,-1,-1,-1,-1,-1,-1,-1};

      init_interpolation_g(&avg_interpolation, src_grid, tgt_grid, 
                           *(struct const_dep_list *)&tgt_corner_to_src_cell,
                           AVERAGE);

      for (i = 0; i < 9; ++i) tgt_points[i] = -1;

      do_interpolation (avg_interpolation, &p_src_points, tgt_points);
      test_interpolation_2x2_avg_b(tgt_points);

      for (i = 0; i < 9; ++i) tgt_points[i] = -1;

      copy_interpolation(avg_interpolation, &interpolation_copy);
      do_interpolation (interpolation_copy, &p_src_points, tgt_points);
      test_interpolation_2x2_avg_b(tgt_points);
      free_interpolation(&interpolation_copy);

      struct interpolation wavg_interpolation;

      init_interpolation_g(&wavg_interpolation, src_grid, tgt_grid, 
                           *(struct const_dep_list *)&tgt_corner_to_src_cell,
                           WAVERAGE);

      for (i = 0; i < 9; ++i) tgt_points[i] = -1;

      do_interpolation (wavg_interpolation, &p_src_points, tgt_points);
      test_interpolation_2x2_wavg_b(tgt_points);

      for (i = 0; i < 9; ++i) tgt_points[i] = -1;

      copy_interpolation(wavg_interpolation, &interpolation_copy);
      do_interpolation (interpolation_copy, &p_src_points, tgt_points);
      test_interpolation_2x2_wavg_b(tgt_points);
      free_interpolation(&interpolation_copy);
      free_dep_list(&tgt_corner_to_src_cell);
   }

   { // tests the callback funtionallity
      unsigned tgt_to_src_corner[18] = {0,8,1,7,2,6,3,5,4,4,5,3,6,2,7,1,8,0};
      unsigned num_src_per_tgt[9] = {2,2,2,2,2,2,2,2,2};
      struct dep_list tgt_src_relation;

      struct interpolation interpolation;

      double src_points[9] = {0,1,2,3,4,5,6,7,8};
      double * p_src_points = src_points;
      double tgt_points[9];

      { // setting up some required data

         init_dep_list(&tgt_src_relation);
         set_dependencies(&tgt_src_relation, 9, num_src_per_tgt, tgt_to_src_corner);
      }

      init_interpolation_g (&interpolation, src_grid, tgt_grid,
                            *(struct const_dep_list *)&tgt_src_relation,
                            AVERAGE);

      int callback_test;

      register_interpolation_adjustment(&interpolation, callback_function,
                                        &callback_test);

      callback_test = 0;

      do_interpolation (interpolation, &p_src_points, tgt_points);

      if (callback_test != 1)
         fputs("error in do_interpolation (callback function was not called)\n",stderr);
   }

   { // tests routine clear_target_points
      unsigned tgt_to_src_corner[18] = {0,8,1,7,2,6,3,5,4,4,5,3,6,2,7,1,8,0};
      unsigned num_src_per_tgt[9] = {2,2,2,2,2,2,2,2,2};
      struct dep_list tgt_src_relation;

      struct interpolation interpolation;

      double src_points[9] = {0,1,2,3,4,5,6,7,8};
      double * p_src_points = src_points;
      double tgt_points[9] = {-1,-1,-1,-1,-1,-1,-1,-1,-1};

      { // setting up some required data

         init_dep_list(&tgt_src_relation);
         set_dependencies(&tgt_src_relation, 9, num_src_per_tgt, tgt_to_src_corner);
      }

      init_interpolation_g (&interpolation, src_grid, tgt_grid,
                            *(struct const_dep_list *)&tgt_src_relation,
                            AVERAGE);

      unsigned tgt_points_to_clear[3] = {2,5,8};

      clear_target_points (&interpolation, tgt_points_to_clear, 3);

      do_interpolation (interpolation, &p_src_points, tgt_points);

      test_interpolation_3x3_clear_tgt(tgt_points);
   }

   { // tests routine clear_target_points
      unsigned tgt_to_src_corner[18] = {0,8,1,7,2,6,3,5,4,4,5,3,6,2,7,1,8,0};
      unsigned num_src_per_tgt[9] = {2,2,2,2,2,2,2,2,2};
      struct dep_list tgt_src_relation;

      struct interpolation interpolation;

      double src_points[9] = {0,1,2,3,4,5,6,7,8};
      double * p_src_points = src_points;
      double tgt_points[9] = {-1,-1,-1,-1,-1,-1,-1,-1,-1};

      { // setting up some required data

         init_dep_list(&tgt_src_relation);
         set_dependencies(&tgt_src_relation, 9, num_src_per_tgt, tgt_to_src_corner);
      }

      init_interpolation_g (&interpolation, src_grid, tgt_grid,
                            *(struct const_dep_list *)&tgt_src_relation,
                            AVERAGE);

      unsigned src_points_to_clear[3] = {0,1,2};

      clear_source_points (&interpolation, src_points_to_clear, 3, 0);

      do_interpolation (interpolation, &p_src_points, tgt_points);

      test_interpolation_3x3_clear_src(tgt_points);
   }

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

void test_interpolation_2x2_avg_a (double * result) {

   unsigned i;

   for (i = 0; i < 9; ++i) {

      if (result[i] != 4)
         fputs("error in do_interpolation (result)\n",stderr);
   }
}

void test_interpolation_2x2_avg_b (double * result) {

   unsigned i;
   double ref[9] = {2, 3, -1, 5, 6, -1, -1, -1, -1};

   for (i = 0; i < 9; ++i) {

      if (result[i] != ref[i])
         fputs("error in do_interpolation (result)\n",stderr);
   }
}

void test_interpolation_2x2_wavg_b (double * result) {

   unsigned i;
   double const e = 1e-4; // trigonometric functions are very inaccurate ;)
   double ref[9] = {2, 3, -1, 5, 6, -1, -1, -1, -1};

   for (i = 0; i < 9; ++i) {

      if (fabs(result[i] - ref[i]) > e)
         fputs("error in do_interpolation (result)\n",stderr);
   }
}

void test_interpolation_3x3_clear_tgt (double * result) {

   unsigned i;
   double ref[9] = {4,4,-1,4,4,-1,4,4,-1};

   for (i = 0; i < 9; ++i) {

      if (result[i] != ref[i])
         fputs("error in clear_target_points (result)\n",stderr);
   }
}

void test_interpolation_3x3_clear_src (double * result) {

   unsigned i;
   double ref[9] = {4,3.5,3,4,4,4,3,3.5,4};

   for (i = 0; i < 9; ++i) {

      if (result[i] != ref[i])
         fputs("error in clear_source_points (result)\n",stderr);
   }
}

int callback_function(void * user_data, double ** dummy1, double * dummy2) {

   (*(int*)user_data)++;

   return 0;
}
