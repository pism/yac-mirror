/**
 * @file patch_recovery.h
 * @brief Routines for the superconvergence patch recovery technique
 *
 * Locations for Gauss Quadrature points
 *
 * @copyright Copyright  (C)  2013 Rene Redler <rene.redler@mpimet.mpg.de>
 *
 * @version 1.0
 * @author Rene Redler <rene.redler@mpimet.mpg.de>
 */
/*
 * Keywords:
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler <rene.redler@mpimet.mpg.de>
 *             Hendryk Bockelmann <bockelmann@dkrz.de>
 *
 * URL: https://redmine.dkrz.de/doc/YAC/html/index.html
 *
 * This file is part of YAC.
 *
 * YAC is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 * YAC is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with YAC.  If not, see <http://www.gnu.org/licenses/gpl.txt>.
 */

#ifndef PATCH_RECOVERY_H
#define PATCH_RECOVERY_H

#include "grid.h"

struct xyz_triangle {
   double a[3];
   double b[3];
   double c[3];
};

struct xyz_polygon {
   int num_vertices;
   double *x;
   double *y;
   double *z;
};

/* Interface to LAPACK routines

   dgels: solve the linear least squares problem  min || b - Pa ||^2

   P_1 = a0 + a1 * x + a2 * y
   P_2 = a0 + a1 * x + a2 * y + a3 * x^2 + a4 * x * y + a5 * y^2
   P_3 = a0 + a1 * x + a2 * y + a3 * x^2 + a4 * x * y + a5 * y^2 + a6 * x^2 * y + a6 * y^2 * x + a8 * x^3 + a9 * y^3

   For P_1 and for Gauss points, this would look like e.g.:

   P_10 = a0 + a1 * 3 + a2 * 2
   P_11 = a0 + a1 * 3 + a2 * 4
   P_12 = a0 + a1 * 2 + a2 + 3
   P_13 = a0 + a1 * 3 + a2 + 2
   P_14 = a0 + a1 * 2 + a2 + 4

   b[0] = 2
   b[1] = 3
   b[2] = 2
   b[3] = 5
   b[4] = 4

     3x5 matrix P a

      | 1 3 2 |              b0
      | 1 3 4 |  | a0 |      b1
      | 1 2 3 |  | a1 |  =   b2
      | 1 3 2 |  | a2 |      b3
      | 1 2 4 |              b4

    double P[9] = {1, 1, 1, 1, 1, 3, 3, 2, 3, 2, 2, 4, 3, 2, 4};
    double b[5] = {2, 3, 2, 5, 4};

    int M    = 5;
    int N    = 3;
    int nrhs = 1;
    int lda  = 5;
    int ldb  = 5;
    int info;

    lapack: least squares solution to the overdetermined linear system A*X = B */
    extern void dgels_ ( char* trans, int* m, int* n, int* nrhs, double* a, int* lda,
                         double* b, int* ldb, double* work, int* lwork, int* info );

    /* lapack: LU decomposition of a general matrix */
    extern void dgetrf_ (int* m, int *n, double* A, int* lda, int* ipiv, int* info );

    /* lapack: generate inverse of a matrix given its LU decomposition */
    extern void dgetri_ (int* n, double* A, int* lda, int* ipiv, double* work, int* lwork, int* info );

/**  Calculation of abscissas for Gauss-Legendre Polynomials
  *  for Linear-Domain Gauss-Legendre Quadratures
  *
  *  Adopted from Numerical Recipes 3rd Ed., Press et. al., 2007.
  *
  *  For results see e.g.
  *
  *  - http://processingjs.nihongoresources.com/bezierinfo/legendre-gauss-values.php
  *  - http://en.wikipedia.org/wiki/Gaussian_quadrature
  *  - http://de.wikipedia.org/wiki/Gau%C3%9F-Quadratur
  *
  *
  *  Given an n this routine returns arrays x and w of lengths n,
  *  containing the abscissas of the Gauss-Legendre
  *  n-point quadrature formula in the interval [-1,1].
  *
  *  @param[in]  n         size of abscissa and weight
  *  @param[out] abscissa  abscissa of the Gauss-Legendre n-point quadrature formula
  *
 **/

void linear_gauss_legendre ( unsigned n, double * abscissa );

/**  Tables of abscissas for Gaussian Quadrature for triangles
  *
  *  Numbers taken from Earth System Modeling Framework
  *  ESMCI_Quadrature.C,v 1.5.4.1 2012/01/06
  *
  *  A program to calculate locations is available from
  *
  *  http://people.sc.fsu.edu/~jburkardt/f_src/dunavant/dunavant.html
  *
  *  D.A. Dunavant, 1985: High Efficient Symmetrical Gaussian Quadrature
  *     Rules for the Triangle, J. Num. Engineering, Vol. 21, 1129 - 1148. 
  *
  *  Note 1:
  *
  *  For each weight a triple of locations is obtained. Because of the
  *  dependency e.g. for order 1
  *
  *               locs[0] + locs[1] + locs[2] - 1 = 0
  *
  *  it is sufficient to provide only locs[0] and locs[1]
  *
  *  Note 2:
  *
  *  The weights given by Dunavant (1985) differ by a factor 2.
  *
  *  @param[in]  n         size of abscissa and weight
  *  @param[out] abscissa  abscissa of the Gauss-Legendre n-point quadrature formula
  *
 **/

void triangle_gauss_legendre ( unsigned n, double * abscissa ) ;

/**  Gaussian Quadrature points (abscissa) for 2D quads a particular order
  *
  *  @param[in]  order     order of the polynomial
  *  @param[out] abscissa  x,y coordinates of the Gauss-Legendre points
  *
 **/

void quad_2d_locations ( unsigned order, double * abscissa );

/**  Number of Gaussian Quadrature points (abscissa) for 2D triangle
  *
  *  @param[in]  order     order of the polynomial
  *
 **/

unsigned get_number_of_quadrature_points ( unsigned order );

/**  Number of coefficients of the polynom
  *
  *  @param[in]  order     order of the polynomial
  *
 **/

unsigned get_nbr_polynomial_coefficients ( int order );

/**  Conversion of Gaussian Quadrature points in 3D
  *
  *  The  Gaussian Quadrature points r are provided for the reference triangle
  *  and are transformed to points X in the model element (defined by triangle_nodes)
  *  using an affine mapping. Extended to 3D. A unit tetrahedron
  *
  *          a = (1,0,0); b = (0,1,0); c = (0,0,1), d= (0,0,0)
  *
  *  is used to construct the affine mapping. The tetrahedron is rotated such that
  *  the face a-b-d (equal to the the unit triangle in the plane) is mapped onto
  *  the sphere.
  *
  *  x = A x r + c
  *
  *  see e.g.
  *
  *  Mark S. Gockenbach (2006): Understanding and Implementing the Finite Element Method, Chap. 4.6
  *
  *  or
  *
  *  http://people.sc.fsu.edu/~jburkardt/presentations/cg_lab_mapping_triangles.pdf
  *
  *
  *  @param[in]  nbr_points           number of points to be transformed
  *  @param[in]  triangle             containing the xyz vertex coordinates of the target triangle
  *  @param[in]  reference_location   Gauss quadrature points of the reference triangle
  *  @param[out] transformed_location transformed Gauss quadrature points
  *
 **/

void reference_to_xyz_triangle ( unsigned nbr_points, struct xyz_triangle triangle,
                                 double * reference_location,
                                 double * transformed_location );

/**  The inverse operation to reference_to_triangle_3D
  *
  *  The  Gaussian Quadrature points r are provided for the reference triangle
  *  and are transformed to points X in the model element (defined by triangle_nodes)
  *  using an affine mapping.
  *
  *   r = A⁻1 ( x -c )
  *
  *  see e.g.
  *
  *  Mark S. Gockenbach (2006): Understanding and Implementing the Finite Element Method, Chap. 4.6
  *
  *  or
  *
  *  http://people.sc.fsu.edu/~jburkardt/presentations/cg_lab_mapping_triangles.pdf
  *
  *
  *  @param[in]  nbr_points           number of points to be transformed
  *  @param[in]  triangle             containing the xyz vertex coordinates of the target triangle
  *  @param[in]  reference_location   Gauss quadrature points of the reference triangle
  *  @param[out] transformed_location transformed Gauss quadrature points
  *
 **/

void xyz_triangle_to_reference ( unsigned nbr_points,  struct xyz_triangle triangle,
                                 double * reference_location,
                                 double * transformed_location );

/**  Transformation of Gaussian Quadrature points from unit squares into 2d-quadrilaterals
  *
  *  The  Gaussian Quadrature points r are provided for the reference rectangle
  *  and are transformed to points X in the model element (defined by nodes of the quadrilateral).
  *
  *  see http://www.geometrictools.com/Documentation/PerspectiveMappings.pdf
  *      http://math.stackexchange.com/questions/13404/mapping-irregular-quadrilateral-to-a-rectangle
  *      http://www.gamedev.net/topic/596392-uv-coordinate-on-a-2d-quadrilateral/#entry4779201
  *
  *  Here we used the formula as given on page 15 in
  *
  *  Paul S. Heckbert, 1989: Fundamentals of Texture Mapping and Image Warping,
  *  Master Thesis, University of California, Berkley
  *
  *  (first pubished by Michael Faux and John Pratt, 1979: Computational geometry for design and manufacture)

  *  @param[in]  nbr_points           number of points to be transformed
  *  @param[in]  cell                 containing the vertex coordinates of the target quadrilateral
  *  @param[in]  reference_location   Gauss quadrature points of the reference triangle
  *  @param[out] transformed_location transformed Gauss quadrature points
  *
 **/

void reference_to_xy_quadrilateral ( unsigned nbr_points, struct grid_cell cell,
                                     double * reference_location,
                                     double * transformed_location );

/**  Transformation of Gaussian Quadrature points from unit squares into 3d-quadrilaterals
  *
  *  The  Gaussian Quadrature points r are provided for the reference rectangle
  *  and are transformed to points X in the model element (defined by nodes of the quadrilateral).
  *  For doing this the quadrilateral is split into an upper and lower triangle. All quadrature
  *  points of the unit square falling into the unit triangle x + y <=1 are transformed into
  *  the lower triangle, next all quadrature points of the unit square falling into the unit
  *  triangle x + y < 1 are transformed into the upper triangle in the quadrilateral. This
  *  is possible as quadrature points are symmetrical with reference to the diagonal.

  *  @param[in]  gauss_order          gauss_order
  *  @param[in]  cell                 containing the vertex coordinates of the target quadrilateral
  *  @param[in]  reference_location   Gauss quadrature points of the reference triangle
  *  @param[out] transformed_location transformed Gauss quadrature points
  *
 **/

void reference_to_xyz_quadrilateral ( unsigned gauss_order, struct grid_cell cell,
                                      double * reference_location,
                                      double * transformed_location );

/**  Transformation of Gaussian Quadrature points from unit triangle into triangles of a 3d-polygon
  *
  *  The  Gaussian Quadrature points r are provided for the reference rectangle
  *  and are transformed to points X in the model element (defined by nodes of the polygon).
  *  For doing this the polygon is split into triangles consisting of two adjacent vertices
  *  of the polygon an the barycenter of the vertices.
  *
  *  @param[in]  gauss_order          gauss_order
  *  @param[in]  num_vertices         number of vertices of the polygon
  *  @param[in]  polygon              containing the xyz vertex coordinates of the target polygon
  *  @param[in]  reference_location   Gauss quadrature points of the reference triangle
  *  @param[out] transformed_location transformed Gauss quadrature points
  *
 **/

void reference_to_xyz_polygon ( unsigned num_gauss_points, unsigned num_vertices,
                                struct xyz_polygon polygon,
                                double * reference_location,
                                double * transformed_location );

/**  Set the polynomial terms x, y, z, xyz, etc.
  *
  *  Triples of locations (x,y,z) are provided on input. Based on the requested order of the
  *  polynomial the linear, quadratic and cubic terms for the matrix P are calculated
  *  to later solve Pa = b.
  *  
  *  @param[in]  order        order of the polynomial ( 0 | 1 | 2 | 3 ), determines the number of columns
  *  @param[in]  nbr_rows     number of rows of P, i.e. the number of coordinates
  *  @param[in]  coordinates  cartesian coordinates
  *  @param[in]  reference    reference by which the patch will be shifted
  *  @param[out] PT           returned matrix
  *
 **/

void set_polynomial_terms ( unsigned order, unsigned nbr_rows, double * coordinates, double * reference, double *PT );

/**  Determine the unknown coefficients used a least square fit
  *
  *  Triples of b(x,y,z) are provided on input. Based on the requested order of the
  *  polynomial the linear, quadratic and cubic terms for the matrix P are calculated
  *  to later solve Pa = b.
  *  
  *  @param[in]  nbr_points  number of sampling (Gauss) points
  *  @param[in]  nbr_coeff   number of coefficients of the polynomial
  *  @param[in]  PT          polynomial terms x, y, z, xyz, ... for locations of Gauss points
  *  @param[out] a           unknown coefficients
  *  @param[in]  b           value at Gauss points
  *
 **/

void get_polynomial_coefficients ( unsigned nbr_points, unsigned nbr_coeff, double *PT, double *a, double *b );

/**  Returns the nbr_cells weights for a given target location in the patch
  *
  *  @param[in] nbr_points       number of patch points for the polynomial
  *  @param[in] nbr_coeff        number of coefficients of the polynomial
  *  @param[in] nbr_cells        number of cells in the patch
  *  @param[in] nbr_gausspoints  number of gauss points per cell
  *  @param[in] Pt               polynomial terms evaluated at target location
  *  @param[in] PT               matrix containing the polynomial terms evaluated at patch points
  *  @param[in] weight           weights for target point point
  *
 **/

void patch_P0weights ( unsigned nbr_points, unsigned nbr_coeff, unsigned nbr_cells, unsigned nbr_gausspoints, double *Pt, double *PT, double *weight );

/**  Returns the value at a given target location in the patch
  *
  *  takes nbr_points weights calculated by patch_weights and the nbr_points
  *  functions values at the patch points.
  *
  *  @param[in] nbr_cells   number of cells in the patch
  *  @param[in] weight      weights[nbr_cells] for target point
  *  @param[in] fi          function values at cells
  *
 **/

double patch_P0value ( unsigned nbr_cells, double *weight, double *fi );

/**  Returns a value at a given location in the patch
  *
  *  Pairs of locations (x,y) are provided on input. Based on the requested order of the
  *  polynomial the linear, quadratic and cubic terms for the matrix P are calculated
  *  to later solve Pa = b.
  *  
  *  @param[in] nbr_points  number of patch points for the polynomial
  *  @param[in] nbr_coeff   number of coefficients of the polynomial
  *  @param[in] Pt          polynomial terms evaluated at target location
  *  @param[in] PT          matrix containing the polynomial terms evaluated at patch points
  *  @param[in] fi          function values at patch points
  *
 **/

double patch_value_alt1 ( unsigned nbr_points, unsigned nbr_coeff, double *Pt, double *PT, double *fi );

/**  Returns a value at a given location in the patch
  *
  *  Pairs of locations (x,y) are provided on input. Based on the requested order of the
  *  polynomial the linear, quadratic and cubic terms for the matrix P are calculated
  *  to later solve Pa = b.
  *  
  *  @param[in] nbr_coeff   number of coefficients of the polynomial
  *  @param[in] PT          transposed of matrix P containing the polynomial terms
  *  @param[in] a           coefficients of the polynomial
  *
 **/

double patch_value_alt2 ( unsigned nbr_coeff, double *PT, double *a );

/**  Linear algebra: calculates the inverse of a matrix a of dim n x n.
  *
  *  @param[in] A           transposed of matrix P containing the polynomial terms
  *  @param[in] n           number of rows an columns of A
  *
 **/

void inverse ( double* A, int n );

/**  Linear algebra: calculates the transposed matrix a of dim m x n.
  *
  *  @param[in]  A          matrix A
  *  @param[out] B          transposed of A
  *  @param[in]  m          number of rows (columns) of A (B)
  *  @param[in]  n          number of columns (rows) of A (B)
  *
 **/

void transposed ( double* A, double* B, int m, int n );

/**  Linear algebra: calculates the transposed matrix a of dim m x n.
  *
  *  @param[in]  A          matrix A
  *  @param[in]  d_a1       number of rows of A
  *  @param[in]  d_a2       number of columns of A, needs to be equal to d_b1
  *  @param[in]  B          matrix A
  *  @param[in]  d_b1       number of rows of B, needs to be equal to d_a2
  *  @param[in]  d_b2       number of columns of B
  *  @param[out] C          matrix C = A B
  *  @param[in]  d_c1       number of rows of C, needs to be equal to d_a1
  *  @param[in]  d_c2       number of columns of C, needs to be equal to d_b2
  *
 **/

int mmdotprod ( double* A, int d_a1, int d_a2, double* B, int d_b1, int d_b2,  double* C, int d_c1, int d_c2 );

#endif // PATCH_RECOVERY_H
