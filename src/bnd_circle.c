#include <math.h>
#include <stdlib.h>

#include "geometry.h"
#include "utils.h"
#include "grid.h"

/** \file bnd_circle.c
 *  \brief Set of functions to calculate a bounding circle around a certain set of points.
 *
 **/

static double const tol = 1.0e-12;
static double const pi = 3.14159265358979323846;
static double const rad = 3.14159265358979323846 / 180.0;

double get_vector_angle_rad(double a_vector[3], double b_vector[3]) {

   return acos(a_vector[0]*b_vector[0]+a_vector[1]*b_vector[1]+a_vector[2]*b_vector[2]);
}

double get_dist_rad(double a_lon, double a_lat, double b_lon, double b_lat) {

   return acos(sin(a_lat)*sin(b_lat)+cos(a_lat)*cos(b_lat)*cos(a_lon - b_lon));
}

  /* Taken from http://www.geoclub.de/viewtopic.php?f=54&t=29689

     Further information:
     http://en.wikipedia.org/wiki/List_of_common_coordinate_transformations */

static void LLtoXYZ(double lon, double lat, double p_out[]) {
   
      lat += pi * 0.5;
      p_out[0] = sin(lat) * cos(lon);
      p_out[1] = sin(lat) * sin(lon);
      p_out[2] = cos(lat);
}

static void XYZtoLL (double p_in[], double * lon, double * lat) {
   *lon = atan2(p_in[1] , p_in[0]);
   *lat = acos(p_in[2]) - pi * 0.5;
}

void get_cell_bounding_circle(struct grid_cell cell,
                              struct bounding_circle * bnd_circle) {

   static unsigned buffer_size = 0;
   static double * rad_coords_x = NULL;
   static double * rad_coords_y = NULL;

   if (buffer_size < cell.num_corners) {

      free(rad_coords_x), free(rad_coords_y);
      buffer_size = cell.num_corners;
      rad_coords_x = malloc(buffer_size * sizeof(*rad_coords_x));
      rad_coords_y = malloc(buffer_size * sizeof(*rad_coords_y));
   }

   unsigned i, j;

   for (i = 0; i < cell.num_corners; ++i) {

      rad_coords_x[i] = rad * cell.coordinates_x[i];
      rad_coords_y[i] = rad * cell.coordinates_y[i];
   }

   double max_angle;
   unsigned max_i, max_j;

   max_angle = 0, max_i = 0; max_j = 1;

   // get biggest angle
   for(i = 0; i < cell.num_corners; ++i) {

      for (j = i + 1; j < cell.num_corners; ++j) {

         double curr_angle;

         curr_angle = get_dist_rad(rad_coords_x[i], rad_coords_y[i],
                                   rad_coords_x[j], rad_coords_y[j]);

         if (curr_angle > max_angle) {

            max_angle = curr_angle;
            max_i = i;
            max_j = j;
         }
      }
   }

   double p1[3], p2[3], p3[3], norm;

   norm = 0;

   // get middle point
   LLtoXYZ(rad_coords_x[max_i], rad_coords_y[max_i], p1);
   LLtoXYZ(rad_coords_x[max_j], rad_coords_y[max_j], p2);

   for (i = 0; i < 3; ++i)
      p3[i] = p1[i] + p2[i], norm += p3[i] * p3[i];

   norm = 1.0 / sqrt(norm);

   for (i = 0; i < 3; ++i)
      bnd_circle->base_vector[i] = p3[i] * norm;

   bnd_circle->inc_angle = max_angle * 0.5;
}

void get_grid_bounding_circle(struct grid grid,
                              struct bounding_circle * bnd_circle) {

   unsigned num_grid_cells;

   num_grid_cells = get_num_grid_cells(grid);

   if (num_grid_cells == 0) {

      bnd_circle->inc_angle = 0;
      return;
   }

   struct grid_cell cell;

   init_grid_cell(&cell);

   get_grid_cell(grid, 0, &cell);

   get_cell_bounding_circle(cell, bnd_circle);

   unsigned i, j;
   struct bounding_circle curr_bnd_circle;
   double base_vector_angle;

   for (i = 1; i < num_grid_cells; ++i) {

      get_grid_cell(grid, i, &cell);
      get_cell_bounding_circle(cell, &curr_bnd_circle);

#ifdef DEBUG
      XYZtoLL(curr_bnd_circle.base_vector, curr_bnd_circle.base_point+0,
              curr_bnd_circle.base_point+1);
#endif
      // check whether the bounding circle of the cell is within the current
      // global bounding circle
      base_vector_angle = get_vector_angle_rad(bnd_circle->base_vector,
                                               curr_bnd_circle.base_vector);

      if (bnd_circle->inc_angle <
          base_vector_angle + curr_bnd_circle.inc_angle) {

         double adjust, norm, new_base_vector[3];

         adjust = curr_bnd_circle.inc_angle / bnd_circle->inc_angle;
         norm = 0;

         for (j = 0; j < 3; ++j) {

            new_base_vector[j] = bnd_circle->base_vector[j] +
                                         curr_bnd_circle.base_vector[j] * adjust;
            norm += new_base_vector[j] * new_base_vector[j];
         }

         norm = 1.0 / sqrt(norm);

         for (j = 0; j < 3; ++j)
            new_base_vector[j] *= norm;

#ifdef DEBUG
         XYZtoLL(bnd_circle->base_vector, bnd_circle->base_point+0,
                 bnd_circle->base_point+1);
#endif

         bnd_circle->inc_angle =
            MAX(get_vector_angle_rad(new_base_vector,
                                     curr_bnd_circle.base_vector)
                +curr_bnd_circle.inc_angle,
                get_vector_angle_rad(new_base_vector,
                                     bnd_circle->base_vector)
                +bnd_circle->inc_angle);

         for (j = 0; j < 3; ++j)
            bnd_circle->base_vector[j] = new_base_vector[j];

         if (bnd_circle->inc_angle >= pi) {

            bnd_circle->inc_angle = pi;
            break;
         }
      }
   }

   free_grid_cell(&cell);

   XYZtoLL(bnd_circle->base_vector, bnd_circle->base_point+0,
           bnd_circle->base_point+1);
}

unsigned extents_overlap(struct bounding_circle * extent_a,
                         struct bounding_circle * extent_b) {

   double angle;

   angle = get_vector_angle_rad(extent_a->base_vector, extent_b->base_vector);

   return angle - tol <= MAX(extent_a->inc_angle, extent_b->inc_angle);
}

static void check_array_size_cell(struct grid_cell ** array, unsigned * curr_array_size,
                                  unsigned requested_size) {

   unsigned const array_inc_size = 1024 / sizeof(array[0]);

   if (requested_size > *curr_array_size) {

      *curr_array_size = array_inc_size * ((requested_size + array_inc_size) / array_inc_size);
      *array = realloc (*array, *curr_array_size * sizeof (array[0][0]));
   }
}

static void check_array_size_uint(unsigned ** array, unsigned * curr_array_size,
                                  unsigned requested_size) {

   unsigned const array_inc_size = 1024 / sizeof(array[0]);

   if (requested_size > *curr_array_size) {

      *curr_array_size = array_inc_size * ((requested_size + array_inc_size) / array_inc_size);
      *array = realloc (*array, *curr_array_size * sizeof (array[0][0]));
   }
}

void get_matching_grid_cells(struct grid * grid, struct bounding_circle extent,
                             struct grid_cell ** matching_cells,
                             unsigned * curr_matching_cells_array_size,
                             unsigned ** local_ids, unsigned * curr_local_ids_array_size,
                             unsigned * num_matching_cells, unsigned offset) {

   unsigned num_grid_cells;

   num_grid_cells = get_num_grid_cells(*grid);

   unsigned i, j;
   struct grid_cell cell;
   double dist;

   *num_matching_cells = 0;

   init_grid_cell(&cell);

   for (i = 0; i < num_grid_cells; ++i) {

      get_grid_cell(*grid, i, &cell);

      for (j = 0; j < cell.num_corners; ++j) {

         dist = get_dist_rad(cell.coordinates_x[j]*rad, cell.coordinates_y[j]*rad,
                             extent.base_point[0], extent.base_point[1]);

         if (dist - tol <= extent.inc_angle) {

            if (matching_cells != NULL) {
               check_array_size_cell(matching_cells, curr_matching_cells_array_size,
                                     *num_matching_cells + offset + 1);
               (*matching_cells)[offset + *num_matching_cells] = cell;
            }

            if (local_ids != NULL) {
               check_array_size_uint(local_ids, curr_local_ids_array_size,
                                     *num_matching_cells + offset + 1);
               (*local_ids)[offset + *num_matching_cells] = i;
            }

            ++*num_matching_cells;

            break;
         }
      }
   }
   free_grid_cell(&cell);
}
