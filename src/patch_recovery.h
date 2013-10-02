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
    // least squares solution to the overdetermined linear system A*X = B
    extern void dgels_ ( char* trans, int* m, int* n, int* nrhs, double* a, int* lda,
                         double* b, int* ldb, double* work, int* lwork, int* info );

    // LU decomposition of a general matrix with lapack
    extern void dgetrf_(int* M, int *N, double* A, int* lda, int* IPIV, int* INFO);

    // generate inverse of a matrix given its LU decomposition with lapack
    extern void dgetri_(int* N, double* A, int* lda, int* IPIV, double* WORK, int* lwork, int* INFO);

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
  *   Numbers taken from Earth System Modeling Framework
  *   ESMCI_Quadrature.C,v 1.5.4.1 2012/01/06 
  *
  *   A program to calculate locations is available from
  *
  *   http://people.sc.fsu.edu/~jburkardt/f_src/dunavant/dunavant.html
  *
  *   D.A. Dunavant, 1985: High Efficient Symmetrical Gaussian Quadrature
  *     Rules for the Triangle, J. Num. Engineering, Vol. 21, 1129 - 1148. 
  *
  *   Note 1:
  *
  *   For each weight a triple of locations is obtained. Because of the
  *   dependency e.g. for order 1
  *
  *               locs[0] + locs[1] + locs[2] - 1 = 0
  *
  *   it is sufficient to provide only locs[0] and locs[1]
  *
  *   Note 2:
  *
  *  The weights given by Dunavant (1985) differ by a factor 2.
  *
  *  @param[in]  n         size of abscissa and weight
  *  @param[out] abscissa  abscissa of the Gauss-Legendre n-point quadrature formula
  *
 **/

void triangle_gauss_legendre ( unsigned n, double * abscissa ) ;

/**  Gaussian Quadrature points (abscissa) for 2D triangles for a particular order
  *
  *  @param[in]  order       order of the polynomial
  *  @param[in]  nbr_points  number of quadrature points
  *  @param[out] abscissa    x,y coordinates of the Gauss-Legendre points
  *
 **/

void tri_2d_locations ( unsigned order, unsigned nbr_points, double * abscissa );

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
  *  @param[in]  dim       dimension of the polynomial (2D or 3D)
  *  @param[in]  order     order of the polynomial
  *
 **/

unsigned get_nbr_polynomial_coefficients ( int dim, int order );

/**  Conversion of Gaussian Quadrature points
  *
  *  The  Gaussian Quadrature points r are provided for the reference triangle
  *  and are transformed to points X in the model element (defined by triangle_nodes)
  *  using an affine mapping.
  *
  *  X = A x r + c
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
  *  @param[in]  cell                 containing the vertex coordinates of the target triangle
  *  @param[in]  reference_location   Gauss quadrature points of the reference triangle
  *  @param[out] transformed_location transformed Gauss quadrature points
  *
 **/

void reference_to_triangle ( unsigned nbr_points, struct grid_cell cell,
                             double * reference_location,
                             double * transformed_location );

/**  The inverse operation to reference_to_triangle
  *
  *  it delivers the locations of any set of points inside the original triangle
  *  (defined by triangle_nodes) in the reference triangle.
  *
  *  r = A(^-1) x ( X - c )
  *
  *  @param[in]  nbr_points          number of points to be transformed
  *  @param[in]  cell                containing the vertex coordinates of the target triangle
  *  @param[out] reference_location  Gauss quadrature points of the reference triangle
  *  @param[in] transformed_location transformed Gauss quadrature points
  *
  **/

void triangle_to_reference ( unsigned nbr_points, struct grid_cell cell,
                             double * reference_location,
                             double * transformed_location );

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
  *  X = A x r + c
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
  *  @param[in]  cell                 containing the vertex coordinates of the target triangle
  *  @param[in]  reference_location   Gauss quadrature points of the reference triangle
  *  @param[out] transformed_location transformed Gauss quadrature points
  *
 **/

void reference_to_triangle_3D ( unsigned nbr_points, struct grid_cell cell,
                                double * reference_location,
                                double * transformed_location );

/**  The inverse operation to reference_to_triangle_3D
  *
  *  The  Gaussian Quadrature points r are provided for the reference triangle
  *  and are transformed to points X in the model element (defined by triangle_nodes)
  *  using an affine mapping.
  *
  *  X = A x r + c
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
  *  @param[in]  cell                 containing the vertex coordinates of the target triangle
  *  @param[in]  reference_location   Gauss quadrature points of the reference triangle
  *  @param[out] transformed_location transformed Gauss quadrature points
  *
 **/

void triangle_3D_to_reference ( unsigned nbr_points,  struct grid_cell cell,
                                double * reference_location,
                                double * transformed_location );

/**  Transformation of Gaussian Quadrature points from unit squares into quadrilaterals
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

void reference_to_quadrilateral ( unsigned nbr_points, struct grid_cell cell,
                                  double * reference_location,
                                  double * transformed_location );

/**  Set the polynomial terms x, y, xy, etc.
  *
  *  Pairs of locations (x,y) are provided on input. Based on the requested order of the
  *  polynomial the linear, quadratic and cubic terms for the matrix P are calculated
  *  to later solve Pa = b.
  *  
  *  @param[in]  order        order of the polynomial ( 1 | 2 | 3 ), determines the number of columns
  *  @param[in]  nbr_rows     number of rows of P, i.e. the number of coordinates
  *  @param[in]  coordinates  cartesian coordinates
  *  @param[in]  reference    reference by which the patch will be shifted
  *  @param[out] P            returned matrix
  *
 **/

void set_2d_polynomial_terms ( unsigned order, unsigned nbr_rows, double * coordinates, double * reference, double *P );

/**  Determine the unknown coefficients used a least square fit
  *
  *  Pairs of b(x,y) are provided on input. Based on the requested order of the
  *  polynomial the linear, quadratic and cubic terms for the matrix P are calculated
  *  to later solve Pa = b.
  *
  *  @param[in]  nbr_points  number of sampling (Gauss) points
  *  @param[in]  nbr_coeff   number of coefficients of the polynomial
  *  @param[in]  P           polynomial terms x, y, xy, ... for locations of Gauss points
  *  @param[out] a           unknown coefficients
  *  @param[in]  b           value at Gauss points
  *
 **/

void set_3d_polynomial_terms ( unsigned order, unsigned nbr_rows, double * coordinates, double * reference, double *P );

/**  Determine the unknown coefficients used a least square fit
  *
  *  Pairs of b(x,y) are provided on input. Based on the requested order of the
  *  polynomial the linear, quadratic and cubic terms for the matrix P are calculated
  *  to later solve Pa = b.
  *  
  *  @param[in]  nbr_points  number of sampling (Gauss) points
  *  @param[in]  nbr_coeff   number of coefficients of the polynomial
  *  @param[in]  P           polynomial terms x, y, z, xyz, ... for locations of Gauss points
  *  @param[out] a           unknown coefficients
  *  @param[in]  b           value at Gauss points
  *
 **/

void get_polynomial_coefficients ( unsigned nbr_points, unsigned nbr_coeff, double *P, double *a, double *b );

/**  Set the polynomial terms x, y, xy, etc.
  *
  *  Pairs of locations (x,y) are provided on input. Based on the requested order of the
  *  polynomial the linear, quadratic and cubic terms for the matrix P are calculated
  *  to later solve Pa = b.
  *
  *  @param[in]  order        order of the polynomial ( 1 | 2 | 3 ), determines the number of columns
  *  @param[in]  nbr_rows     number of rows of P, i.e. the number of coordinates
  *  @param[in]  coordinates  cartesian coordinates
  *  @param[in]  reference    reference by which the patch will be shifted
  *  @param[out] P            returned matrix
  *
 **/

void gnomonic_projection ( unsigned nbr_points, double deg_lam_c, double deg_phi_c,
                           double *deg_lam, double *deg_phi, double *x, double *y );

/**  Returns a value at a given location in the patch
  *
  *  Pairs of locations (x,y) are provided on input. Based on the requested order of the
  *  polynomial the linear, quadratic and cubic terms for the matrix P are calculated
  *  to later solve Pa = b.
  *  
  *  @param[in] nbr_points  number of points
  *  @param[in] nbr_coeff   number of coefficients of the polynomial
  *  @param[in] Pt          matrix P containing the polynomial term for the target
  *  @param[in] P           matrix P containing the polynomial terms for the points
  *  @param[in] fi          function value at points
  *
 **/

double patch_value ( unsigned nbr_points, unsigned nbr_coeff, double *Pt, double *P, double *fi );

/**  Returns a value at a given location in the patch
  *
  *  Pairs of locations (x,y) are provided on input. Based on the requested order of the
  *  polynomial the linear, quadratic and cubic terms for the matrix P are calculated
  *  to later solve Pa = b.
  *  
  *  @param[in] nbr_coeff   number of coefficients of the polynomial
  *  @param[in] P           matrix P containing the polynomial terms
  *  @param[in] a           coefficients of the polynomial
  *
 **/

double patch_value_alt ( unsigned nbr_coeff, double *P, double *a );

double patch_value_short ( unsigned nbr_points, unsigned nbr_coeff, double *Pt, double *PT, double *fi );

/**  Linear algebra: calculates the inverse of a matrix a of dim n x n.
  *
  *  @param[in] A           matrix P containing the polynomial terms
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
