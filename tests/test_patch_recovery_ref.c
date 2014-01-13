/**
 * @file test_patch_recovery_ref.c
 *
 * @copyright Copyright  (C)  2013 DKRZ, MPI-M
 *
 * @version 1.0
 *
 * @author Rene Redler <rene.redler@mpimet.mpg.de>
 *
 */
/*
 * Keywords:
 *
 * Maintainer: Rene Redler <rene.redler@mpimet.mpg.de>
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

#include "tests.h"
#include "grid.h"
#include "geometry.h"
#include "patch_recovery.h"

int main (void) {

  // loop indices

  unsigned i, j, i_src, j_src, nc;

  // define source grid

  double vertex_x_src[7] = {-3,-2,-1,0,1,2,3};
  double vertex_y_src[6] = {-3,-2,-1,0,1,2};

  for ( i = 0; i < 7; ++i ) vertex_x_src[i] *= rad;
  for ( i = 0; i < 6; ++i ) vertex_y_src[i] *= rad;

  double source_cell_value[30] ;
  for ( i = 0; i < 30; ++i ) source_cell_value[i] = (float) (i+1);

  // define target grid

  double vertex_x_tgt[6] = {-2.5,-1.5,-0.5,0.5,1.5,2.5};
  double vertex_y_tgt[7] = {-2.5,-1.5,-0.5,0.5,1.5,2.5,3.5};

  for ( i = 0; i < 6; ++i ) vertex_x_tgt[i] *= rad;
  for ( i = 0; i < 7; ++i ) vertex_y_tgt[i] *= rad;

  double point_x_tgt[5] = {-2,-1,0,1,2};
  double point_y_tgt[6] = {-2,-1,0,1,2,3};

  for ( i = 0; i < 5; ++i ) point_x_tgt[i] *= rad;
  for ( i = 0; i < 6; ++i ) point_y_tgt[i] *= rad;

  // general

  double coordinates_x[4], coordinates_y[4];

#define MAX_POLYGON_SIZE 4

  struct xyz_polygon polygon[MAX_POLYGON_SIZE];
  for ( i = 0; i < MAX_POLYGON_SIZE; ++i ) {
    polygon[i].x = malloc ( 4 * sizeof(*(polygon[i].x)));
    polygon[i].y = malloc ( 4 * sizeof(*(polygon[i].y)));
    polygon[i].z = malloc ( 4 * sizeof(*(polygon[i].z)));
  }

  double weight[MAX_POLYGON_SIZE];

  unsigned ii[MAX_POLYGON_SIZE];
  unsigned jj[MAX_POLYGON_SIZE];

  double *abscissa;
  double *abscissa_3d;
  double *sampling_points;

  double *PT_target;
  double *PT;

  unsigned polynom_order = 3;
  unsigned gauss_order = 3;

  unsigned num_coefficients = get_num_polynomial_coefficients ( polynom_order );
  unsigned num_gauss_points = get_number_of_quadrature_points ( gauss_order );
  unsigned num_sampling_points = 4 * num_gauss_points;
  unsigned num_total_sampling_points[MAX_POLYGON_SIZE];
 
 for ( i = 0; i < MAX_POLYGON_SIZE; ++i )
    num_total_sampling_points[i] = num_sampling_points;

  abscissa = malloc ( num_gauss_points * 2 * sizeof(*abscissa));
  abscissa_3d = malloc ( num_gauss_points * 3 * sizeof(*abscissa_3d));
  sampling_points = malloc ( num_sampling_points * MAX_POLYGON_SIZE * 3 * sizeof(*sampling_points));

  PT_target =  malloc ( num_coefficients * sizeof(*PT_target));
  PT = malloc ( MAX_POLYGON_SIZE * num_sampling_points * num_coefficients * sizeof(*PT) );

  // get the sampling points for the whole patch

  triangle_gauss_legendre ( gauss_order, abscissa );

  for ( i = 0; i < num_gauss_points; ++i ) {
    abscissa_3d[i*3+0] = abscissa[i*2+0];
    abscissa_3d[i*3+1] = abscissa[i*2+1];
    abscissa_3d[i*3+2] = 0.0;
  }

  // loop over all target cells

  for ( j = 0; j < 6; ++j ) {
    for ( i = 0; i < 5; ++i ) {

      // build patch

      unsigned ipoly = 0;

      for ( j_src = 0; j_src < 5; ++j_src ) {
        for ( i_src = 0; i_src < 6; ++i_src ) {

          double xyz[3];

          if ( ( ( vertex_x_tgt[i]   >= vertex_x_src[i_src]       &&
                   vertex_x_tgt[i]   <= vertex_x_src[i_src+1] )   ||
                 ( vertex_x_tgt[i+1] >= vertex_x_src[i_src]       &&
                   vertex_x_tgt[i+1] <= vertex_x_src[i_src+1] ) ) &&

               ( ( vertex_y_tgt[j]   >= vertex_y_src[j_src]       &&
                   vertex_y_tgt[j]   <= vertex_y_src[j_src+1] )   ||
                 ( vertex_y_tgt[j+1] >= vertex_y_src[j_src]       &&
                   vertex_y_tgt[j+1] <= vertex_y_src[j_src+1] ) ) ) {
            
            coordinates_x[0] = vertex_x_src[i_src  ]; coordinates_y[0] = vertex_y_src[j_src  ];
            coordinates_x[1] = vertex_x_src[i_src+1]; coordinates_y[1] = vertex_y_src[j_src  ];
            coordinates_x[2] = vertex_x_src[i_src+1]; coordinates_y[2] = vertex_y_src[j_src+1];
            coordinates_x[3] = vertex_x_src[i_src  ]; coordinates_y[3] = vertex_y_src[j_src+1];

            for ( nc = 0; nc < 4; ++nc ) {
              LLtoXYZ ( coordinates_x[nc], coordinates_y[nc], xyz );
              polygon[ipoly].x[nc] = xyz[0];
              polygon[ipoly].y[nc] = xyz[1];
              polygon[ipoly].z[nc] = xyz[2];
            }

            ii[ipoly] = i_src;
            jj[ipoly] = j_src;

            polygon[ipoly].num_vertices = 4;
            ++ipoly;
            // printf ( "Target Cell %d %d : Source Cell %d %d : Patch %d\n", i, j, i_src, j_src, ipoly );
          }
        }
      }

      if ( ipoly == 0 ) continue;

      for ( nc = 0; nc < ipoly; ++nc ) 
        reference_to_xyz_polygon ( num_gauss_points, polygon[nc],
                                   abscissa_3d, &sampling_points[nc*3*num_sampling_points] );

      double target_xyz[3];
      LLtoXYZ( point_x_tgt[i], point_y_tgt[j], target_xyz );

      // 1st) Determine Polynomial terms PT for each integration point

      unsigned num_points = ipoly * num_sampling_points;
      set_polynomial_terms ( polynom_order, num_points, sampling_points, target_xyz, PT );

      // 2nd) Get the polynomial for the target point

      set_polynomial_terms ( polynom_order, 1, target_xyz, target_xyz, PT_target );

      // 3rd) Get the weights for the target point

      for ( nc = 0; nc < MAX_POLYGON_SIZE; ++nc ) weight[nc] = 0.0;

      patch_P0weights ( num_points, num_coefficients, ipoly, num_total_sampling_points,
			PT_target, PT, weight );

      double value = 0.0;
      for ( nc = 0; nc < ipoly; ++nc )
	value += weight[nc]*source_cell_value[jj[nc]*6+ii[nc]];

      printf (" Weight %d %d : %f %f %f %f : %f \n", i, j, weight[0], weight[1], weight[2], weight[3], value );

    } // i-loop
  } // j-loop

  // free memory

  for ( i = 0; i < MAX_POLYGON_SIZE; ++i ) {
    free(polygon[i].x);
    free(polygon[i].y);
    free(polygon[i].z);
  }

  free(abscissa);
  free(abscissa_3d);
  free(sampling_points);

  free(PT);
  free(PT_target);
}

