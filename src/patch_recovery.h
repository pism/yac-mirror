#ifndef PATCH_RECOVERY_H
#define PATCH_RECOVERY_H


/** \file patch_recovery.h
 *  \brief Routines for the superconvergence patch recovery technique
 *
 *         Weights and locations for Gauss Quadrature points
 **/

/**  Calculation of abscissas and weights for Gauss-Legendre Polynomials
  *  for Linear-Domain Gauss-Legendre Quadratures
  *
  *  Adopted from Numerical Recipies 3rd Ed., Press et. al., 2007.
  *
  *  For results see e.g.
  *
  *  - http://processingjs.nihongoresources.com/bezierinfo/legendre-gauss-values.php
  *  - http://en.wikipedia.org/wiki/Gaussian_quadrature
  *  - http://de.wikipedia.org/wiki/Gau%C3%9F-Quadratur
  *
  *
  *  Given an n this routine returns arrays x and w of lengths n,
  *  containing the abscissas and weights of the Gauss-Legendre
  *  n-point quadrature formula in the intervall [-1,1].
  *
  *  @param[in]  n         size of abscissa and weight
  *  @param[out] abscissa  abscissa of the Gauss-Legendre n-poit quadrature formula
  *  @param[out] weight    weights of the Gauss-Legendre n-poit quadrature formula
  *
 **/

void linear_gauss_legendre ( unsigned n, double * abscissa, double * weight );

/**  Tables of abscissas and weights for Gaussian Quadrature for triangles
  *
  *   Numbers taken from Earth System Modeling Framework
  *   ESMCI_Quadrature.C,v 1.5.4.1 2012/01/06 
  *
  *   A program to calculate weights and locations is available from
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
  *  @param[out] abscissa  abscissa of the Gauss-Legendre n-poit quadrature formula
  *  @param[out] weight    weights of the Gauss-Legendre n-poit quadrature formula
  *
 **/

void triangle_2d_gauss_legendre ( unsigned order, double * locs, double * wgts ) ;

/**  abscissas and weights for Gaussian Quadrature for 2D triangles
  *
  *  @param[in]  order     order of the polynomial
  *  @param[out] abscissa  x,y coordinates of the Gauss-Legendre points
  *  @param[out] weight    weights for the Gauss-Legendre n-point quadrature formula
  *
 **/

void tri_2d_weights ( unsigned order, double * locations, double * weights );

/**  abscissas and weights for Gaussian Quadrature for 2D quadrilaterals
  *
  *  @param[in]  order     order of the polynomial
  *  @param[out] abscissa  x,y coordinates of the Gauss-Legendre points
  *  @param[out] weight    weights for the Gauss-Legendre n-point quadrature formula
  *
 **/

void quad_2d_weights ( unsigned order, double * locations, double * weights );

#endif // PATCH_RECOVERY_H
