#include <stdlib.h>
#include <math.h>
#include "coupham.h"

static double const tol = 1.0e-12;
static double const pi = 3.14159265358979323846;

// taken from http://www.geoclub.de/viewtopic.php?f=54&t=29689
static void LLtoXYZ(struct point p_in, double p_out[]) {
   
      p_in.lat += 90.0;
      p_out[0] = sin(p_in.lat * pi/180.0) * cos(p_in.lon * pi/180.0);
      p_out[1] = sin(p_in.lat * pi/180.0) * sin(p_in.lon * pi/180.0);
      p_out[2] = cos(p_in.lat * pi/180.0);
}

static void XYZtoLL (double p_in[], struct point * p_out)
{
   p_out->lon = atan2(p_in[1] , p_in[0]) * 180.0/pi;
   p_out->lat = acos(p_in[2]) * 180.0/pi - 90.0;
}

// compute the intersection points of two great circles
// if p and q are != NULL they contain the intersection points
// the return value is : 0 if the intersection points are neither between
//                         (a and b) or (c and d)
//                      -1 if the great circles are identically
//                         (p, q will not be set in this case)
//                       1st bit will be set if p is between a and b
//                       2nd bit will be set if q is between a and b
//                       3rd bit will be set if p is between c and d
//                       4th bit will be set if q is between c and d
// based on http://www.geoclub.de/viewtopic.php?f=54&t=29689
int gcxgc (struct edge edge_a, struct edge edge_b,
           struct point * p, struct point * q) {

   double a_[3], b_[3], c_[3], d_[3], e[3];

   // TODO check for check for special case: meridian

   LLtoXYZ(edge_a.points[0], a_);
   LLtoXYZ(edge_a.points[1], b_);
   LLtoXYZ(edge_b.points[0], c_);
   LLtoXYZ(edge_b.points[1], d_);

   e[0] = a_[1] * b_[2] - a_[2] * b_[1];
   e[1] = a_[2] * b_[0] - a_[0] * b_[2];
   e[2] = a_[0] * b_[1] - a_[1] * b_[0];

   double f1, f2;

   // compute cos between e and c_/d_ times length of e
   f1 = e[0] * c_[0] + e[1] * c_[1] + e[2] * c_[2];
   f2 = e[0] * d_[0] + e[1] * d_[1] + e[2] * d_[2];

   // if both great circles are nearly identically
   if ((fabs(f1) < tol) && (fabs(f2) < tol)) return -1;

   double n;
   double g[3];

   // compute line intersection of both planes defined by the two great circles
   if (fabs(f1) > fabs(f2)) {

      n = - (f2 / f1);

      g[0] = n * c_[0] + d_[0];
      g[1] = n * c_[1] + d_[1];
      g[2] = n * c_[2] + d_[2];

   } else {

      n = - (f1 / f2);

      g[0] = c_[0] + n * d_[0];
      g[1] = c_[1] + n * d_[1];
      g[2] = c_[2] + n * d_[2];
   }

   // normalise g
   n = sqrt(g[0] * g[0] + g[1] * g[1] + g[2] * g[2]);

   g[0]=g[0]/n;
   g[1]=g[1]/n;
   g[2]=g[2]/n;

   // determine p and q
   double p_[3], q_[3];

   p_[0]= g[0];
   p_[1]= g[1];
   p_[2]= g[2];

   q_[0]=-p_[0];
   q_[1]=-p_[1];
   q_[2]=-p_[2];

   // set p and q
   if (p != 0) XYZtoLL(p_, p);
   if (q != 0) XYZtoLL(q_, q);

   // compute angle between a->p, a->q and a->b
   double angle_ap, angle_aq, angle_ab;
   
   angle_ap = acos(a_[0]*p_[0] + a_[1]*p_[1] + a_[2]*p_[2]);
   angle_aq = acos(a_[0]*q_[0] + a_[1]*q_[1] + a_[2]*q_[2]);
   angle_ab = acos(a_[0]*b_[0] + a_[1]*b_[1] + a_[2]*b_[2]);

   // compute angle between c->p, c->q, c->d
   double angle_cp, angle_cq, angle_cd;

   angle_cp = acos(c_[0]*p_[0] + c_[1]*p_[1] + c_[2]*p_[2]);
   angle_cq = acos(c_[0]*q_[0] + c_[1]*q_[1] + c_[2]*q_[2]);
   angle_cd = acos(c_[0]*d_[0] + c_[1]*d_[1] + c_[2]*d_[2]);

   // evaluate angles

   int result;

   result = 0;
   if (angle_ap <= angle_ab + tol) result |= 1 << 0;
   if (angle_aq <= angle_ab + tol) result |= 1 << 1;
   if (angle_cp <= angle_cd + tol) result |= 1 << 2;
   if (angle_cq <= angle_cd + tol) result |= 1 << 3;

   return result;
}

static int intersect (struct grid_cell const cell_a, unsigned edge_a,
                      struct grid_cell const cell_b, unsigned edge_b) {

   // transform points into cartesian coordinates

   // compute surface norms

   // compute intersection line vector

   // compute intersection point

   // transform back into lon lat coordinates

   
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