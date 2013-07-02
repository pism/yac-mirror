/**
 * @file test_area.c
 *
 * @copyright Copyright  (C)  2013 DKRZ, MPI-M
 *
 * @version 1.0
 *
 * @author Moritz Hanke <hanke@dkrz.de>
 *         Rene Redler  <rene.redler@mpimet.mpg.de>
 *
 * Keywords:
 *
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler  <rene.redler@mpimet.mpg.de>
 *
 * URL: https://redmine.dkrz.de/doc/YAC/html/index.html
 *
 * This file is part of YAC.
 *
 * YAC is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * YAC is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with YAC.  If not, see <http://www.gnu.org/licenses/gpl.txt>.
 *
 */

#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include "clipping.h"
#include "area.h"
#include "tests.h"

//#define VERBOSE

int main (void) {

  struct polygon Quin;
  struct polygon Quad;
  struct polygon Tri;

  double area;

  Quin.vertex = malloc( 5 * sizeof(Quin.vertex[0]) );
  Quad.vertex = malloc( 4 * sizeof(Quad.vertex[0]) );
  Tri.vertex  = malloc( 3 * sizeof(Tri.vertex[0])  );

  Quin.M = 5;
  Quad.M = 4;
  Tri.M  = 3;

#ifdef VERBOSE
  puts ("----- calculating area -----\n");
#endif
   
  /* set the test data over the Equator

             0.0 (lon)
             0.5 (lat)
             / \
            /   \
  -0.5     /     \  0.5
   0.0     \     /  0.0
            \   /
             \ /
             0.0
            -0.5         
  */

  Quad.vertex[0].lon =  0.5*rad;
  Quad.vertex[0].lat =  0.0*rad;
  Quad.vertex[1].lon =  0.0*rad;
  Quad.vertex[1].lat =  0.5*rad;
  Quad.vertex[2].lon = -0.5*rad;
  Quad.vertex[2].lat =  0.0*rad;
  Quad.vertex[3].lon =  0.0*rad;
  Quad.vertex[3].lat = -0.5*rad;

  area = polygon_approx_area ( Quad );
#ifdef VERBOSE
  printf ( "Approx area of quad     over Equator    is %f sqr Km \n", area );
#endif

  area = girards_area ( Quad );
#ifdef VERBOSE
  printf ( "Girard area of quad     over Equator    is %f sqr Km \n", area );
#endif

  area = polygon_area ( Quad );
#ifdef VERBOSE
  printf ( "ICON   area of quad     over Equator    is %f sqr km\n", area );
#endif

  area = pole_area ( Quad );
#ifdef VERBOSE
  printf ( "pole   area of quad     over Equator    is %f sqr km\n", area );
#endif

  area = huiliers_area ( Quad );
#ifdef VERBOSE
  printf ( "huiliers area of quad     over Equator    is %f sqr km\n", area );
#endif

  /* Triangle, half of the above Quad */

  Tri.vertex[0].lon = Quad.vertex[0].lon;
  Tri.vertex[0].lat = Quad.vertex[0].lat;
  Tri.vertex[1].lon = Quad.vertex[1].lon;
  Tri.vertex[1].lat = Quad.vertex[1].lat;
  Tri.vertex[2].lon = Quad.vertex[2].lon;
  Tri.vertex[2].lat = Quad.vertex[2].lat;

  area = polygon_approx_area ( Tri );
#ifdef VERBOSE
  printf ( "Approx area of triangle over Equator    is %f sqr Km \n", area );
#endif

  area = girards_area ( Tri );
#ifdef VERBOSE
  printf ( "Girard area of triangle over Equator    is %f sqr Km \n", area );
#endif

  area = triangle_area ( Tri );
#ifdef VERBOSE
  printf ( "ICON   area of triangle over Equator    is %f sqr km\n", area );
#endif

  area = pole_area ( Tri );
#ifdef VERBOSE
  printf ( "pole   area of triangle over Equator    is %f sqr km\n", area );
#endif

  area = huiliers_area ( Tri );
#ifdef VERBOSE
  printf ( "huiliers area of triangle over Equator    is %f sqr km\n", area );
#endif

  /* set the test data over the Equator

  -0.5               0.5 (lon)
  0.5  -----------  0.5 (lat)
       |         |
       |         |
       |         |
       |         |
       |         |
  -0.5  -----------  0.5
  -0.5              -0.5

  */

  Quad.vertex[0].lon = -0.5*rad;
  Quad.vertex[0].lat = -0.5*rad;
  Quad.vertex[1].lon =  0.5*rad;
  Quad.vertex[1].lat = -0.5*rad;
  Quad.vertex[2].lon =  0.5*rad;
  Quad.vertex[2].lat =  0.5*rad;
  Quad.vertex[3].lon = -0.5*rad;
  Quad.vertex[3].lat =  0.5*rad;

  area = polygon_approx_area ( Quad );
#ifdef VERBOSE
  printf ( "Approx area of quad     over Equator    is %f sqr Km \n", area );
#endif

  area = girards_area ( Quad );
#ifdef VERBOSE
  printf ( "Girard area of quad     over Equator    is %f sqr Km \n", area );
#endif

  area = polygon_area ( Quad );
#ifdef VERBOSE
  printf ( "ICON   area of quad     over Equator    is %f sqr km\n", area );
#endif

  area = pole_area ( Quad );
#ifdef VERBOSE
  printf ( "pole   area of quad     over Equator    is %f sqr km\n", area );
#endif

  area = huiliers_area ( Quad );
#ifdef VERBOSE
  printf ( "huiliers area of quad     over Equator    is %f sqr km\n", area );
#endif


  /* Half of the above Quad */

  Tri.vertex[0].lon = Quad.vertex[0].lon;
  Tri.vertex[0].lat = Quad.vertex[0].lat;
  Tri.vertex[1].lon = Quad.vertex[1].lon;
  Tri.vertex[1].lat = Quad.vertex[1].lat;
  Tri.vertex[2].lon = Quad.vertex[3].lon;
  Tri.vertex[2].lat = Quad.vertex[3].lat;

  area = polygon_approx_area ( Tri );
#ifdef VERBOSE
  printf ( "Approx area of triangle over Equator    is %f sqr Km \n", area );
#endif

  area = girards_area ( Tri );
#ifdef VERBOSE
  printf ( "Girard area of triangle over Equator    is %f sqr Km \n", area );
#endif

  area = triangle_area ( Tri );
#ifdef VERBOSE
  printf ( "ICON   area of triangle over Equator    is %f sqr km\n", area );
#endif

  area = polygon_area ( Tri );
#ifdef VERBOSE
  printf ( "ICON   area of triangle over Equator    is %f sqr km\n", area );
#endif

  area = pole_area ( Tri );
#ifdef VERBOSE
  printf ( "pole   area of triangle over Equator    is %f sqr km\n", area );
#endif

  area = huiliers_area ( Tri );
#ifdef VERBOSE
  printf ( "huiliers area of triangle over Equator    is %f sqr km\n", area );
#endif

  Tri.vertex[0].lon = -150.0*rad;
  Tri.vertex[0].lat =  -60.0*rad;
  Tri.vertex[1].lon = -180.0*rad;
  Tri.vertex[1].lat =  -60.0*rad;
  Tri.vertex[2].lon = -180.0*rad;
  Tri.vertex[2].lat =  -90.0*rad;

  area = polygon_approx_area ( Tri );
#ifdef VERBOSE
  printf ( "Approx area of triangle over South Pole is %f sqr Km \n", area );
#endif

  area = girards_area ( Tri );
#ifdef VERBOSE
  printf ( "Girard area of triangle over South Pole is %f sqr Km \n", area );
#endif

  area = triangle_area ( Tri );
#ifdef VERBOSE
  printf ( "ICON   area of triangle over South Pole is %f sqr km\n", area );
#endif

  area = polygon_area ( Tri );
#ifdef VERBOSE
  printf ( "ICON   area of triangle over South Pole is %f sqr km\n", area );
#endif

  area = pole_area ( Tri );
#ifdef VERBOSE
  printf ( "pole   area of triangle over South Pole is %f sqr km\n", area );
#endif

  area = huiliers_area ( Tri );
#ifdef VERBOSE
  printf ( "huiliers area of triangle over South Pole is %f sqr km\n", area );
#endif

  /* set the test data over the North Pole

  90.0                0.0 (lon)
  89.5  -----------  89.5 (lat)
        |         |
        |         |
        |    x    |
        |         |
        |         |
  180.0  ----------- 270.0
  89.5               89.5

  */

  Quad.vertex[0].lon =   0.0*rad;
  Quad.vertex[0].lat =  89.5*rad;
  Quad.vertex[1].lon =  90.0*rad;
  Quad.vertex[1].lat =  89.5*rad;
  Quad.vertex[2].lon =-180.0*rad;
  Quad.vertex[2].lat =  89.5*rad;
  Quad.vertex[3].lon = -90.0*rad;
  Quad.vertex[3].lat =  89.5*rad;

  area = polygon_approx_area ( Quad );
#ifdef VERBOSE
  printf ( "Approx area of quad     over North Pole is %f sqr Km \n", area );
#endif

  area = girards_area ( Quad );
#ifdef VERBOSE
  printf ( "Girard area of quad     over North Pole is %f sqr Km \n", area );
#endif

  area = polygon_area ( Quad );
#ifdef VERBOSE
  printf ( "ICON   area of quad     over North Pole is %f sqr km\n", area );
#endif

  area = pole_area ( Quad );
#ifdef VERBOSE
  printf ( "pole   area of quad     over North Pole is %f sqr km\n", area );
#endif

  area = huiliers_area ( Quad );
#ifdef VERBOSE
  printf ( "huiliers area of quad     over North Pole is %f sqr km\n", area );
#endif

  Quad.vertex[0].lon =  -180.0*rad;
  Quad.vertex[0].lat =    60.0*rad;
  Quad.vertex[1].lon =  -150.0*rad;
  Quad.vertex[1].lat =    60.0*rad;
  Quad.vertex[2].lon =  -150.0*rad;
  Quad.vertex[2].lat =    90.0*rad;
  Quad.vertex[3].lon =  -180.0*rad;
  Quad.vertex[3].lat =    90.0*rad;

  area = polygon_approx_area ( Quad );
#ifdef VERBOSE
  printf ( "Approx area of quad     near North Pole is %f sqr Km \n", area );
#endif

  area = girards_area ( Quad );
#ifdef VERBOSE
  printf ( "Girard area of quad     near North Pole is %f sqr Km \n", area );
#endif

  area = polygon_area ( Quad );
#ifdef VERBOSE
  printf ( "ICON   area of quad     near North Pole is %f sqr km\n", area );
#endif

  area = pole_area ( Quad );
#ifdef VERBOSE
  printf ( "pole   area of quad     near North Pole is %f sqr km\n", area );
#endif

  area = huiliers_area ( Quad );
#ifdef VERBOSE
  printf ( "huiliers area of quad     near North Pole is %f sqr km\n", area );
#endif

  Quad.vertex[0].lon =  -180.0*rad;
  Quad.vertex[0].lat =   -90.0*rad;
  Quad.vertex[1].lon =  -150.0*rad;
  Quad.vertex[1].lat =   -90.0*rad;
  Quad.vertex[2].lon =  -150.0*rad;
  Quad.vertex[2].lat =   -60.0*rad;
  Quad.vertex[3].lon =  -180.0*rad;
  Quad.vertex[3].lat =   -60.0*rad;

  area = polygon_approx_area ( Quad );
#ifdef VERBOSE
  printf ( "Approx area of quad     near South Pole is %f sqr Km \n", area );
#endif

  area = girards_area ( Quad );
#ifdef VERBOSE
  printf ( "Girard area of quad     near South Pole is %f sqr Km \n", area );
#endif

  /* would deliver NaN
     area = polygon_area ( Quad ); */

#ifdef VERBOSE
  printf ( "ICON   area of quad     near South Pole is %f sqr km\n", area );
#endif

  area = pole_area ( Quad );
#ifdef VERBOSE
  printf ( "pole   area of quad     near South Pole is %f sqr Km \n", area );
#endif

  area = huiliers_area ( Quad );
#ifdef VERBOSE
  printf ( "huiliers area of quad     near South Pole is %f sqr Km \n", area );
#endif

  Quin.vertex[0].lon =  -180.0*rad;
  Quin.vertex[0].lat =    60.0*rad;
  Quin.vertex[1].lon =  -150.0*rad;
  Quin.vertex[1].lat =    60.0*rad;
  Quin.vertex[2].lon =     0.0*rad;
  Quin.vertex[2].lat =    90.0*rad;
  Quin.vertex[3].lon =  -150.0*rad;
  Quin.vertex[3].lat =    90.0*rad;
  Quin.vertex[4].lon =  -180.0*rad;
  Quin.vertex[4].lat =    90.0*rad;

  area = polygon_approx_area ( Quin );
#ifdef VERBOSE
  printf ( "Approx area of quin     near North Pole is %f sqr Km \n", area );
#endif

  area = girards_area ( Quin );
#ifdef VERBOSE
  printf ( "Girard area of quin     near North Pole is %f sqr Km \n", area );
#endif

  area = polygon_area ( Quin );
#ifdef VERBOSE
  printf ( "ICON   area of quin     near North Pole is %f sqr km\n", area );
#endif

  area = pole_area ( Quin );
#ifdef VERBOSE
  printf ( "pole   area of quin     near North Pole is %f sqr km\n", area );
#endif

  area = huiliers_area ( Quin );
#ifdef VERBOSE
  printf ( "huiliers area of quin     near North Pole is %f sqr km\n", area );
#endif

  {
    Quad.vertex[0].lon = 0*rad;
    Quad.vertex[0].lat = 0*rad;
    Quad.vertex[1].lon = 1*rad;
    Quad.vertex[1].lat = 0*rad;
    Quad.vertex[2].lon = 1*rad;
    Quad.vertex[2].lat = 1*rad;
    Quad.vertex[3].lon = 0*rad;
    Quad.vertex[3].lat = 1*rad;

    double base_area = girards_area(Quad);

    /* A dx of 1e-8 deg corresponds to a dx of ~1 mm on the Earth surface */

    double dx[] = {1e-8, 1e-7, 1e-6, 1e-5, 1e-4, 1e-3, 1e-2, 1e-1,
                   0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9};

    for (int i = 0; i < sizeof(dx) / sizeof(dx[0]); ++i) {

      if ((1-dx[i]) == 1) continue;

      Quad.vertex[0].lon = 0*rad;
      Quad.vertex[0].lat = 0*rad;
      Quad.vertex[1].lon = (1-dx[i])*rad;
      Quad.vertex[1].lat = 0*rad;
      Quad.vertex[2].lon = 1*rad;
      Quad.vertex[2].lat = 1*rad;
      Quad.vertex[3].lon = 0*rad;
      Quad.vertex[3].lat = 1*rad;

      Tri.vertex[0].lon = (1-dx[i])*rad;
      Tri.vertex[0].lat = 0*rad;
      Tri.vertex[1].lon = 1*rad;
      Tri.vertex[1].lat = 0*rad;
      Tri.vertex[2].lon = 1*rad;
      Tri.vertex[2].lat = 1*rad;

      double partial_area = girards_area(Quad) + girards_area(Tri);

      if (fabs(base_area - partial_area) >= area_tol)
        PUT_ERR("girards_area computed wrong area\n");

#ifdef VERBOSE
      printf ("accuracy check for (base_area - partial_area) %8.1e sqr km for dx %.1e\n",
              base_area - partial_area, dx[i]);
#endif
    }
  }

  {
    Tri.vertex[0].lon = 0.09817477;
    Tri.vertex[0].lat = 0.353325247;
    Tri.vertex[1].lon = 0.09817477;
    Tri.vertex[1].lat = 0.353335501;
    Tri.vertex[2].lon = 0.098174496;
    Tri.vertex[2].lat = 0.353335609;

    area = girards_area(Tri);

    if (area < 0)
       PUT_ERR("girards_area computed wrong area\n");

#ifdef VERBOSE
    printf ("Girard accuracy check of very small area %.2e sqr km\n", area);
#endif

    area = pole_area(Tri);

    if (area < 0)
       PUT_ERR("pole_area computed wrong area\n");

#ifdef VERBOSE
    printf ("pole   accuracy check of very small area %.2e sqr km\n", area);
#endif

    area = huiliers_area(Tri);

    if (area < 0)
       PUT_ERR("huiliers_area computed wrong area\n");

#ifdef VERBOSE
    printf ("huiliers accuracy check of very small area %.2e sqr km\n", area);
#endif
  }

  {
     double edge_length_deg = 1.0e-8; // ~1.11 mm

#ifdef VERBOSE
     printf ("\n accuracy check for a unit square\n");
     printf (" edge length [m] |       girard       |        plain       |       simple       |        pole        |      huiliers\n");
     printf (" ----------------+--------------------+--------------------+--------------------+--------------------+--------------------\n");
#endif
     for ( unsigned i = 1; i < 11; ++i ) {

        double edge_length_m  = 2 * M_PI * EarthRadius / 360.0 * edge_length_deg * 1.0e3;

        Quad.vertex[0].lon = 0.0;
        Quad.vertex[0].lat = 0.0;
        Quad.vertex[1].lon = edge_length_deg*rad;
        Quad.vertex[1].lat = 0.0;
        Quad.vertex[2].lon = edge_length_deg*rad;
        Quad.vertex[2].lat = edge_length_deg*rad;
        Quad.vertex[3].lon = 0.0;
        Quad.vertex[3].lat = edge_length_deg*rad;

        double g_area = girards_area(Quad) * 1.0e6;
        double p_area = polygon3d_area(Quad) * 1.0e6;
        double t_area = edge_length_m * edge_length_m;
        double s_area = pole_area(Quad) * 1.0e6;
        double h_area =  huiliers_area(Quad) * 1.0e6;

#ifndef VERBOSE
        if (0)
#endif
          printf (" %.8e m|%.8e sqr m|%.8e sqr m|%.8e sqr m|%.8e sqr m|%.8e sqr m\n",
                  edge_length_m, g_area, p_area, t_area, s_area, h_area);


        edge_length_deg *= 10.0;
     }

  }

  free(Quin.vertex);
  free(Quad.vertex);
  free(Tri.vertex);

  return TEST_EXIT_CODE;
}
