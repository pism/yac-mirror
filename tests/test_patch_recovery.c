//#define VERBOSE
#include <stdlib.h>
#include <stdio.h>
#include <math.h>

#include "grid.h"
#include "tests.h"
#include "patch_recovery.h"

int main (void) {

  unsigned nbr_points;

  int i, j, n, order;

  double *abscissa;
  double *weight;

  double *reference_location;
  double *test_location;
  double *triangle_location;
  double *quad_location;

  struct grid_cell test_cell;

  double const epsilon = 1.0e-14;

  /* some tests for quadrilateral functions */

  for ( order = 1; order < 7; ++order ) {

    abscissa = malloc ( order * sizeof(*abscissa) );
    weight   = malloc ( order * sizeof(*weight) );

    linear_gauss_legendre ( order, abscissa, weight );

#ifdef VERBOSE
    for ( i = 0; i < order; ++i ) {
      printf ( "order = %i : weight[%i] = %f, abscissa[%i] = %f \n", order, i, weight[i], i, abscissa[i] );
    }
    printf ( " ----------- \n");
#endif

    free(abscissa);
    free(weight);
  }

  int const dim = 2;

#ifdef VERBOSE
    printf ( " ========== \n");
#endif

  for ( order = 1; order < 7; ++order ) {

    abscissa = malloc ( dim * order * order * sizeof(*abscissa) ); 
    weight   = malloc (       order * order * sizeof(*weight) ); 

    quad_2d_locs_n_weights ( order, abscissa, weight );

#ifdef VERBOSE
    for ( i = 0; i < order; ++i ) {
      for ( j = 0; j < order; ++j ) {
        printf ( "order = %i : %i %i weight = %f, abscissa = %f %f \n", order, i, j,
                 weight[i*order+j], abscissa[(i*order+j)*dim], abscissa[(i*order+j)*dim+1] );
      }
    }
    printf ( " ----------- \n");
#endif
    free(abscissa);
    free(weight);
  }

  /* transformation from reference to real world quadrilateral */

  test_cell.num_corners = 4;
  test_cell.coordinates_x = malloc( test_cell.num_corners * sizeof(*test_cell.coordinates_x) );
  test_cell.coordinates_y = malloc( test_cell.num_corners * sizeof(*test_cell.coordinates_y) );

  test_cell.coordinates_x[0] = 0.0; test_cell.coordinates_y[0] = 0.0;
  test_cell.coordinates_x[1] = 2.0; test_cell.coordinates_y[1] = 0.0;
  test_cell.coordinates_x[2] = 2.0; test_cell.coordinates_y[2] = 2.0;
  test_cell.coordinates_x[3] = 0.0; test_cell.coordinates_y[3] = 2.0;

  order = 3;
  nbr_points = order * order;

  quad_location      = malloc ( dim * nbr_points * sizeof(*quad_location) );
  test_location      = malloc ( dim * nbr_points * sizeof(*test_location) );
  reference_location = malloc ( dim * nbr_points * sizeof(*reference_location) );
  weight             = malloc (       nbr_points * sizeof(*weight) );

  quad_2d_locs_n_weights ( order, reference_location, weight );

#ifdef VERBOSE
  for ( i = 0; i < nbr_points; ++i ) {
    printf ( "locations in reference %f %f \n", reference_location[i*dim], reference_location[i*dim+1] );
  }
#endif

  reference_to_quadrilateral ( nbr_points, test_cell, reference_location, quad_location );

#ifdef VERBOSE
  printf ( " ================= \n");
  for ( i = 0; i < nbr_points; ++i ) {
    printf ( "locations in reference %f %f \n", test_location[i*dim], test_location[i*dim+1] );
  }
#endif

  free (reference_location);
  free (quad_location);
  free (test_location);
  free (weight);
  free (test_cell.coordinates_x);
  free (test_cell.coordinates_y);

  /* some tests for triangle functions */

#ifdef VERBOSE
    printf ( " +++ tri +++ tri +++ tri +++ \n");
#endif

  for ( order = 1; order < 7; ++order ) {

    nbr_points = get_number_of_quadrature_points (order);

    abscissa = malloc ( 2* nbr_points * sizeof(*abscissa) );
    weight   = malloc (    nbr_points * sizeof(*weight  ) );

    triangle_2d_gauss_legendre ( order, abscissa, weight );

#ifdef VERBOSE
    for ( i = 0; i < nbr_points; ++i ) {
      printf ( "order = %i : weight = %f, abscissa %f %f\n", order,
               weight[i], abscissa[2*i], abscissa[2*i+1] );
    }
    printf ( " ----------- \n");
#endif

    free(abscissa);
    free(weight);
  }

#ifdef VERBOSE
    printf ( " ========== \n");
#endif

  test_cell.num_corners = 3;

  for ( order = 1; order < 7; ++order ) {

    nbr_points = get_number_of_quadrature_points (order);

    abscissa = malloc ( test_cell.num_corners * nbr_points * sizeof(*abscissa) );
    weight   = malloc (                         nbr_points * sizeof(*weight)   );

    tri_2d_locs_n_weights ( order, abscissa, weight );

#ifdef VERBOSE
    for ( i = 0; i < nbr_points; ++i ) {
      printf ( "order = %i : weight = %f, abscissa %f %f %f \n", order, weight[i],
               abscissa[i*test_cell.num_corners],
               abscissa[i*test_cell.num_corners+1],
               abscissa[i*test_cell.num_corners+2] );
    }
    printf ( " ----------- \n");
#endif

    free(abscissa);
    free(weight);

  }

  /* transformations between reference and real world triangle */

  test_cell.coordinates_x = malloc( test_cell.num_corners * sizeof(*test_cell.coordinates_x) );
  test_cell.coordinates_y = malloc( test_cell.num_corners * sizeof(*test_cell.coordinates_y) );

  test_cell.coordinates_x[0] = 0.0; test_cell.coordinates_y[0] = 0.0;
  test_cell.coordinates_x[1] = 0.0; test_cell.coordinates_y[1] = 2.0;
  test_cell.coordinates_x[2] = 3.0; test_cell.coordinates_y[2] = 4.0;

  order = 3;

  nbr_points = get_number_of_quadrature_points (order);

  triangle_location  = malloc ( 2* nbr_points * sizeof(*triangle_location) );
  reference_location = malloc ( 2* nbr_points * sizeof(*reference_location) );
  test_location      = malloc ( 2* nbr_points * sizeof(*test_location) );
  weight             = malloc (    nbr_points * sizeof(*weight) );

  triangle_2d_gauss_legendre ( order, reference_location, weight );

#ifdef VERBOSE
  for ( i = 0; i < nbr_points; ++i ) {
    printf ( "locations in reference %f %f \n", reference_location[i*dim], reference_location[i*dim+1] );
  }
#endif

  reference_to_triangle ( nbr_points, test_cell, reference_location, triangle_location );

  triangle_to_reference ( nbr_points, test_cell, test_location, triangle_location );

#ifdef VERBOSE
  for ( i = 0; i < nbr_points; ++i ) {
    printf ( "locations in reference %f %f \n", test_location[i*dim], test_location[i*dim+1] );
  }
#endif

  for ( i = 0; i < 2*nbr_points; ++i ) {
    if ( fabs(reference_location[i]-test_location[i]) > epsilon )
      PUT_ERR("error in forward and backward transformation \n");
  }

  free (test_location);
  free (reference_location);
  free (triangle_location);
  free (weight);
  free (test_cell.coordinates_x);
  free (test_cell.coordinates_y);

  /* patch recovery test

   Tasks for patch recovery

   - get all elements needed for the current patch
   - (optional) get coordinates of Gauss integration points for each element in the patch (-> goes into P)
   - (optional) get the function values at each Gauss point in the current patch (-> part of b)
   - (optional) get coordinates of nodes for each element in the patch (-> goes into P)
   - (optional) get the value at each node in the current patch (-> part of b)
   - determine P by inserting (x,y) into the different contributions for P

  */

  /* Define a patch of triangles */

  double node_coordinates[24] = { 1.0, 0.0, 3.0, 0.0, 5.0, 0.0,
                                  0.0, 2.0, 2.0, 2.0, 4.0, 2.0, 6.0, 2.0, 
                                  1.0, 4.0, 3.0, 4.0, 5.0, 4.0,
                                  2.0, 6.0, 4.0, 6.0 };

  int connectivity[36] = { 0,  4,  3,
                           0,  1,  4,
                           1,  2,  5,
                           3,  4,  7,
                           4,  5,  8,
                           5,  6,  9,
                           7,  8, 10,
                           8, 11, 10,
                           8,  9, 11 };

  /* Define values at the center of the triangles */

  double tracer[12] = { 2.0, 2.0, 3.0, 3.0, 4.0, 
                        2.0, 3.0, 3.0, 4.0, 4.0,
                        3.0, 4.0, 4.0 };

  struct grid_cell cell[12];
  int ci;

  for ( i = 0; i < 12; ++ i ) {

    cell[i].num_corners   = 3;
    cell[i].coordinates_x = malloc (3 * sizeof(*cell[i].coordinates_x));
    cell[i].coordinates_y = malloc (3 * sizeof(*cell[i].coordinates_y));

    for ( n = 0; n < 3; ++n ) {
      ci = connectivity[i*3+n];
      cell[i].coordinates_x[n] = node_coordinates[ci*2+0];
      cell[i].coordinates_y[n] = node_coordinates[ci*2+1];
    }
  }

  for ( i = 0; i < 12; ++ i ) {
    reference_to_triangle ( nbr_points, cell[i], reference_location, triangle_location );
  }


  for ( i = 0; i < 12; ++ i ) {
    free(cell[i].coordinates_x);
    free(cell[i].coordinates_y);
  }

  return TEST_EXIT_CODE;
}
