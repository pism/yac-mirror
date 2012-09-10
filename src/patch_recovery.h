#ifndef PATCH_RECOVERY_H
#define PATCH_RECOVERY_H


/** \brief Routines for the superconvergence patch recovery technique
 *
 **/

double linear_gauss_legendre ( unsigned n, double * abscissa, double * weight );

/** \brief Abscissas and weights for Gauss-Legendre Polynomials
  *
  *  Linear-Domain Gauss-Legendre Quadratures
  *
  * Adopted from Numerical Recipies 3rd Ed., Press et. al., 2007.
  *
  *  For results see e.g.
  *
  *  http://processingjs.nihongoresources.com/bezierinfo/legendre-gauss-values.php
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

#endif // PATCH_RECOVERY_H
