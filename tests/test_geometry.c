#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include "tests.h"

#include "geometry.h"

static double const rad = 3.14159265358979323846 / 180.0;

int main (void) {

   {
      double base_point[2] = {2.253 * rad, 3.25 * rad};
      double point_a[2] = {2 * rad, 2 * rad};
      double point_b[2] = {1 * rad, 3 * rad};

      double base_vector[3], vector_a[3], vector_b[3];

      LLtoXYZ(base_point[0], base_point[1], base_vector);
      LLtoXYZ(point_a[0], point_a[1], vector_a);
      LLtoXYZ(point_b[0], point_b[1], vector_b);

      double distance_a, distance_b;

      distance_a = get_vector_angle_rad(base_vector, vector_a);
      distance_b = get_vector_angle_rad(base_vector, vector_b);

      if (distance_a >= distance_b)
         PUT_ERR("error in distance calculation\n");
   }

   return TEST_EXIT_CODE;
}
