#include <stdlib.h>
#include <math.h>
#include "coupham.h"

static double const tol = 1.0e-12;
static double const pi = 3.14159265358979323846;
static double const rad = 3.14159265358979323846 / 180.0;
static double const deg = 180.0 / 3.14159265358979323846;

// taken from http://www.geoclub.de/viewtopic.php?f=54&t=29689
static void LLtoXYZ(struct point p_in, double p_out[]) {
   
      p_in.lat += 90.0;
      p_out[0] = sin(p_in.lat * rad) * cos(p_in.lon * rad);
      p_out[1] = sin(p_in.lat * rad) * sin(p_in.lon * rad);
      p_out[2] = cos(p_in.lat * rad);
}

static void XYZtoLL (double p_in[], struct point * p_out)
{
   p_out->lon = atan2(p_in[1] , p_in[0]) * deg;
   p_out->lat = acos(p_in[2]) * deg - 90.0;
}

static void crossproduct (double a[], double b[], double cross[]) {

   cross[0] = a[1] * b[2] - a[2] * b[1];
   cross[1] = a[2] * b[0] - a[0] * b[2];
   cross[2] = a[0] * b[1] - a[1] * b[0];
}

// determines whether p is between a and b (a, b, p are in the same plane AB)
// e_ab is the crossproduct of a and b
static int vector_is_between (double a[], double b[], double p[], double e_ab[]) {

   double cross_ap, cross_pb; // we only need on element of the cross product
   int needed_index;

   needed_index = 0;
   if (fabs(e_ab[1]) > fabs(e_ab[0])) needed_index |= 1;
   if (fabs(e_ab[2]) > fabs(e_ab[0])) needed_index |= 2;
   if (fabs(e_ab[2]) > fabs(e_ab[1])) needed_index |= 4;

   switch (needed_index) {
      case (0): // index 0 is biggest value in e_ab
      case (4):
         cross_ap = a[1] * p[2] - a[2] * p[1];
         cross_pb = p[1] * b[2] - p[2] * b[1];

         return (e_ab[0] > - tol && cross_ap > - tol && cross_pb > - tol) ||
                (e_ab[0] < + tol && cross_ap < + tol && cross_pb < + tol);

      case (1): // index 1 is biggest value in e_ab
      case (3):
         cross_ap = a[2] * p[0] - a[0] * p[2];
         cross_pb = p[2] * b[0] - p[0] * b[2];

         return (e_ab[1] > - tol && cross_ap > - tol && cross_pb > - tol) ||
                (e_ab[1] < + tol && cross_ap < + tol && cross_pb < + tol);

      case (6): // index 2 is biggest value in e_ab
      case (7):
         cross_ap = a[0] * p[1] - a[1] * p[0];
         cross_pb = p[0] * b[1] - p[1] * b[0];


         return (e_ab[2] > - tol && cross_ap > - tol && cross_pb > - tol) ||
                (e_ab[2] < + tol && cross_ap < + tol && cross_pb < + tol);

      default:
         // this function should never reach this point...
         return -1;
   };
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

   double a_[3], b_[3], c_[3], d_[3], e_ab[3], e_cd[3];

   // TODO check for check for special case: meridian

   LLtoXYZ(edge_a.points[0], a_);
   LLtoXYZ(edge_a.points[1], b_);
   LLtoXYZ(edge_b.points[0], c_);
   LLtoXYZ(edge_b.points[1], d_);

   // compute unit vector of ab plane (not normalised)
   crossproduct(a_, b_, e_ab);

   // compute unit vector of cd plane (not normalised)
   crossproduct(c_, d_, e_cd);

   double f1, f2;

   // compute cos between e and c_/d_ times length of e
   f1 = e_ab[0] * c_[0] + e_ab[1] * c_[1] + e_ab[2] * c_[2];
   f2 = e_ab[0] * d_[0] + e_ab[1] * d_[1] + e_ab[2] * d_[2];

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

   int result;

   result = 0;
   if (vector_is_between(a_, b_, p_, e_ab)) result |= 1 << 0;
   if (vector_is_between(a_, b_, q_, e_ab)) result |= 1 << 1;
   if (vector_is_between(c_, d_, p_, e_cd)) result |= 1 << 2;
   if (vector_is_between(c_, d_, q_, e_cd)) result |= 1 << 3;

   return result;
}

// computes the vertex (top most point of a great circle)
// returns 0 if case of an error
int get_vertex_of_gc(struct point a, struct point b, struct point * vertex) {

   // great circle distance between a and b
   double dist_a_b;

   // if a and b are identically -> cannot define a great circle
   if (fabs (a.lat - b.lat) < tol && fabs(a.lon - b.lon) < tol) return 0;
   dist_a_b = acos (sin(a.lat) * sin(b.lat) +
                    cos(a.lat) * cos(b.lat) * cos (b.lon - a.lon));

   // if dist_a_b >= pi -> an edge this long is not supposed
   if (dist_a_b - tol >= pi) return 0;
   // if both a and b are at a pole -> cannot define a greate circle
   if (fabs(180.0 - fabs(a.lat) - fabs(b.lat)) < tol) return 0;

   // if b is not at the north pole
   if (fabs(90.0 - b.lat) > tol) {
   
      // angle between (b->north pole) and (b -> a)
      double alpha;

      alpha = acos ((sin(a.lat) - sin(b.lat) * cos(dist_a_b)) /
                    (cos(b.lat) * sin(dist_a_b)));

      vertex->lat = acos (sin(fabs(alpha)) * cos(b.lat));
      vertex->lon = atan2(1, (tan(alpha) * sin(b.lat))) + a.lon;

   } else {

      // angle between (a->north pole) and (a -> b)
      double alpha;

      alpha = acos ((sin(b.lat) - sin(a.lat) * cos(dist_a_b)) /
                    (cos(a.lat) * sin(dist_a_b)));

      vertex->lat = acos (sin(fabs(alpha)) * cos(a.lat));
      vertex->lon = atan2(1, (tan(alpha) * sin(a.lat))) + b.lon;
   }

   return 1;
}

static double get_angle_rad(double a_lon, double b_lon) {

   while (a_lon - b_lon >   pi) b_lon += 2 * pi;
   while (a_lon - b_lon < - pi) b_lon -= 2 * pi;

   return a_lon - b_lon;
}

static double get_angle_deg(double a_lon, double b_lon) {

   while (a_lon - b_lon >   180) b_lon += 360.0;
   while (a_lon - b_lon < - 180) b_lon -= 360.0;

   return a_lon - b_lon;
}

// compute the intersection points of a great circles (defined by a and b)
// and a circle of latitude (defined by c and d)
// if p and q are != NULL they contain the intersection points
// the return value is : 0 if the intersection points are neither between
//                         (a and b) or (c and d)
//                      -1 if the two circles do not intersect or an error occured
//                       1st bit will be set if p is between a and b
//                       2nd bit will be set if q is between a and b
//                       3rd bit will be set if p is between c and d
//                       4th bit will be set if q is between c and d
// based on http://www.rainerstumpe.de/HTML/kurse3.html
// and http://www.naviuser.at/forum/showpost.php?p=2107&postcount=1
int gcxlatc (struct edge edge_a, struct edge edge_b,
             struct point * p, struct point * q) {

   int result = 0;

   // TODO check for check for special case: meridian

   // if edge a is on the equator
   if (fabs(edge_a.points[0].lat) < tol && fabs(edge_a.points[1].lat) < tol) {

      // there are no intersection points because the great circle is parallel
      // to the small circle
      // in case the small circle is also identically to the equator we have an
      // infinit number of intersection points and hence we cannot return a result
      // as well
      return -1;
   }

   // transform to radiant
   edge_a.points[0].lon *= rad, edge_a.points[0].lat *= rad;
   edge_a.points[1].lon *= rad, edge_a.points[1].lat *= rad;

   // vertex (top most point) of great circle
   struct point vertex;
   if (!get_vertex_of_gc(edge_a.points[0], edge_a.points[1], &vertex)) return -1;

   // latitude of lat circle
   double latc_lat;
   latc_lat = edge_b.points[0].lat * rad;

   // if the highes lat of the great circle is below the small circle
   if (fabs(vertex.lat) < fabs(latc_lat)) return -1;

   double p_lon, q_lon;
   // if the vertex is on the small circle
   if (fabs(vertex.lat - latc_lat) < tol) {

      // p and q are identically to the vertex
      p_lon = q_lon = vertex.lon;

   } else {

      // compute the longitues of the intersection points
      p_lon = vertex.lon + acos(tan(latc_lat)/tan(vertex.lat));
      q_lon = vertex.lon - acos(tan(latc_lat)/tan(vertex.lat));
   }

   // compute angle between a[0]->p, a[0]->q and a[0]->a[1]
   double angle_ap, angle_aq, angle_ab;

   angle_ap = get_angle_rad(edge_a.points[0].lon, p_lon);
   angle_aq = get_angle_rad(edge_a.points[0].lon, q_lon);
   angle_ab = get_angle_rad(edge_a.points[0].lon, edge_a.points[1].lon);

   // compute angle between b[0]->p, b[0]->q, b[0]->b[1]
   double angle_cp, angle_cq, angle_cd;

   angle_cp = get_angle_rad(edge_b.points[0].lon*rad, p_lon);
   angle_cq = get_angle_rad(edge_b.points[0].lon*rad, q_lon);
   angle_cd = get_angle_rad(edge_b.points[0].lon*rad, edge_b.points[1].lon*rad);

   if (angle_ab > 0) {
      if (angle_ap < angle_ab && angle_ap > 0) result |= 1 << 0;
      if (angle_aq < angle_ab && angle_aq > 0) result |= 1 << 1;
   } else {
      if (angle_ap > angle_ab && angle_ap < 0) result |= 1 << 0;
      if (angle_aq > angle_ab && angle_aq < 0) result |= 1 << 1;
   }

   if (angle_cd > 0) {
      if (angle_cp < angle_cd && angle_cp > 0) result |= 1 << 2;
      if (angle_cq < angle_cd && angle_cq > 0) result |= 1 << 3;
   } else {
      if (angle_cp > angle_cd && angle_cp < 0) result |= 1 << 2;
      if (angle_cq > angle_cd && angle_cq < 0) result |= 1 << 3;
   }

   if (p != NULL) p->lon = p_lon*deg, p->lat = edge_b.points[0].lat;
   if (q != NULL) q->lon = q_lon*deg, q->lat = edge_b.points[0].lat;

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