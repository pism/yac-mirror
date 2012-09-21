#include <stdlib.h>
#include <stdio.h>
#include <math.h>

#include "utils.h"
#include "patch_recovery.h"

static double const Pi = 3.14159265358979323846264338327950288;

static unsigned const nbr_gauss_points[7] = {1,3,4,6,7,12,13};

/* Abcissa and weights for 2D elements */

void linear_gauss_legendre ( unsigned order, double * x, double * w ) {

  double const epsilon = 1.0e-14; // relative precision 

  int i, j, m;

  double p1, p2, p3, pp, z, z1;

  /* roots are symmetric in the intervall so we only have to find half of them */

  m = (order+1)/2;

  for ( i = 0; i < m; ++i ) {

    z = cos ( Pi * ( i + 0.75 ) / ( order + 0.5 ) );

    /* Starting with the above approximation to the ith root,
       we enter the main loop of refinement by Newtons's method */

    do {

      p1 = 1.0;
      p2 = 0.0;

      for ( j = 0; j < order; ++j ) {
        p3 = p2;
        p2 = p1;
        p1 = (( 2.0 * j + 1.0  ) * z * p2 - j * p3 ) / ( j + 1 );
      }

      /* p1 is now the desired Legendre polynomial. We next compute pp,
         its derivative, by a standard relation involving also p2, the
         polynomial of one lower order */

      pp = order * ( z * p1 - p2 ) / ( z*z - 1.0 );
      z1 = z;
      z  = z1 - p1/pp;

    } while ( fabs(z-z1) > epsilon );

    /* abcsissa and its symmetric counterpart already scaled to [-1,1] */

    x[i]         = -z;
    x[order-1-i] =  z;

    /* weights and their symmetric counterpart */

    w[i]         = 2.0 / (( 1.0 - z*z) * pp*pp );
    w[order-1-i] = w[i];  
  }

}

void triangle_2d_gauss_legendre ( unsigned order, double * locs, double * wgts ) {

  if ( order == 1 ) {
    wgts[0]  =  0.50000000000000000;
    locs[0]  =  0.33333333333333333;
    locs[1]  =  0.33333333333333333;
  }
  else if ( order == 2 ) {
    wgts[0]  =  0.16666666666666667;
    wgts[1]  =  0.16666666666666667;
    wgts[2]  =  0.16666666666666667;
    locs[0]  =  0.16666666666666667;
    locs[1]  =  0.16666666666666667;
    locs[2]  =  0.66666666666666667;
    locs[3]  =  0.16666666666666667;
    locs[4]  =  0.16666666666666667;
    locs[5]  =  0.66666666666666667;
  }
  else if ( order == 3 ) {
    wgts[0]  = -0.28125000000000000;
    wgts[1]  =  0.26041666666666663;
    wgts[2]  =  0.26041666666666663;
    wgts[3]  =  0.26041666666666663;
    locs[0]  =  0.33333333333333333;
    locs[1]  =  0.33333333333333333;
    locs[2]  =  0.20000000000000000;
    locs[3]  =  0.20000000000000000;
    locs[4]  =  0.60000000000000000;
    locs[5]  =  0.20000000000000000;
    locs[6]  =  0.20000000000000000;
    locs[7]  =  0.60000000000000000;
  }
  else if ( order == 4 ) {
    wgts[0]  =  0.0549758718276610;
    wgts[1]  =  0.0549758718276610;
    wgts[2]  =  0.0549758718276610;
    wgts[3]  =  0.1116907948390055;
    wgts[4]  =  0.1116907948390055;
    wgts[5]  =  0.1116907948390055;
    locs[0]  =  0.091576213509771;
    locs[1]  =  0.091576213509771;
    locs[2]  =  0.816847572980459;
    locs[3]  =  0.091576213509771;
    locs[4]  =  0.091576213509771;
    locs[5]  =  0.816847572980459;
    locs[6]  =  0.445948490915965;
    locs[7]  =  0.445948490915965;
    locs[8]  =  0.108103018168070;
    locs[9]  =  0.445948490915965;
    locs[10] =  0.445948490915965;
    locs[11] =  0.108103018168070;
  }
  else if ( order == 5 ) {
    wgts[0]  =  0.1125000000000000;
    wgts[1]  =  0.0629695902724135;
    wgts[2]  =  0.0629695902724135;
    wgts[3]  =  0.0629695902724135;
    wgts[4]  =  0.066197076394253;
    wgts[5]  =  0.066197076394253;
    wgts[6]  =  0.066197076394253;
    locs[0]  =  0.333333333333333;
    locs[1]  =  0.333333333333333;
    locs[2]  =  0.101286507323456;
    locs[3]  =  0.101286507323456;
    locs[4]  =  0.797426985353087;
    locs[5]  =  0.101286507323456;
    locs[6]  =  0.101286507323456;
    locs[7]  =  0.797426985353087;
    locs[8]  =  0.470142064105115;
    locs[9]  =  0.470142064105115;
    locs[10] =  0.059715871789770;
    locs[11] =  0.470142064105115;
    locs[12] =  0.470142064105115;
    locs[13] =  0.059715871789770;
  }
  else if ( order == 6 ) {
    wgts[0]  =  0.0254224531851035;
    wgts[1]  =  0.0254224531851035;
    wgts[2]  =  0.0254224531851035;
    wgts[3]  =  0.0583931378631895;
    wgts[4]  =  0.0583931378631895;
    wgts[5]  =  0.0583931378631895;
    wgts[6]  =  0.041425537809187;
    wgts[7]  =  0.041425537809187;
    wgts[8]  =  0.041425537809187;
    wgts[9]  =  0.041425537809187;
    wgts[10] =  0.041425537809187;
    wgts[11] =  0.041425537809187;
    locs[0]  =  0.063089014491502;
    locs[1]  =  0.063089014491502;
    locs[2]  =  0.873821971016996;
    locs[3]  =  0.063089014491502;
    locs[4]  =  0.063089014491502;
    locs[5]  =  0.873821971016996;
    locs[6]  =  0.249286745170910;
    locs[7]  =  0.249286745170910;
    locs[8]  =  0.501426509658179;
    locs[9]  =  0.249286745170910;
    locs[10] =  0.249286745170910;
    locs[11] =  0.501426509658179;
    locs[12] =  0.310352451033785;
    locs[13] =  0.053145049844816;
    locs[14] =  0.053145049844816;
    locs[15] =  0.310352451033785;
    locs[16] =  0.636502499121399;
    locs[17] =  0.053145049844816;
    locs[18] =  0.053145049844816;
    locs[19] =  0.636502499121399;
    locs[20] =  0.636502499121399;
    locs[21] =  0.310352451033785;
    locs[22] =  0.310352451033785;
    locs[23] =  0.636502499121399;
  }
  else if ( order == 7 ) {
    wgts[0]  = -0.074785022233835;
    wgts[1]  =  0.087807628716602;
    wgts[2]  =  0.087807628716602;
    wgts[3]  =  0.087807628716602;
    wgts[4]  =  0.0266736178044195;
    wgts[5]  =  0.0266736178044195;
    wgts[6]  =  0.0266736178044195;
    wgts[7]  =  0.0385568804451285;
    wgts[8]  =  0.0385568804451285;
    wgts[9]  =  0.0385568804451285;
    wgts[10] =  0.0385568804451285;
    wgts[11] =  0.0385568804451285;
    wgts[12] =  0.0385568804451285;
    locs[0]  =  0.333333333333333;
    locs[1]  =  0.333333333333333;
    locs[2]  =  0.260345966079038;
    locs[3]  =  0.260345966079038;
    locs[4]  =  0.479308067841923;
    locs[5]  =  0.260345966079038;
    locs[6]  =  0.260345966079038;
    locs[7]  =  0.479308067841923;
    locs[8]  =  0.065130102902216;
    locs[9]  =  0.065130102902216;
    locs[10] =  0.869739794195568;
    locs[11] =  0.065130102902216;
    locs[12] =  0.065130102902216;
    locs[13] =  0.869739794195568;
    locs[14] =  0.312865496004874;
    locs[15] =  0.048690315425316;
    locs[16] =  0.048690315425316;
    locs[17] =  0.312865496004874;
    locs[18] =  0.638444188569809;
    locs[19] =  0.048690315425316;
    locs[20] =  0.048690315425316;
    locs[21] =  0.638444188569809;
    locs[22] =  0.638444188569809;
    locs[23] =  0.312865496004874;
    locs[24] =  0.312865496004874;
    locs[25] =  0.638444188569809;
  }
  else {
    printf ( "Quadrature of order %i not available on triangles.\n", order );
    abort_message ( "ERROR: Quadrature of order not available on triangles", __FILE__, __LINE__ );
  }

}

/* ------------- 2D quadrilateral --------------- */

void quad_2d_locs_n_weights ( unsigned order, double * locations, double * weights ) {

  unsigned i, j;
  double *x, *w;
 
  unsigned const dim = 2;

  x = malloc ( order * sizeof(*x) ) ;
  w = malloc ( order * sizeof(*w) ) ;

  linear_gauss_legendre ( order, x, w );

  for ( i = 0; i < order; ++i ) {
    for ( j = 0; j < order; ++j ) {
      locations[(i*order+j)*dim]   = x[i];
      locations[(i*order+j)*dim+1] = x[j];
      weights[i*order+j] = w[i]*w[j];
    }
  }

  free(x);
  free(w);

}

void reference_to_quadrilateral ( unsigned nbr_points, double * nodes,
                                  double * reference_location,
                                  double * transformed_location ) {
  unsigned i, j, n;
  unsigned const dim       = 2;
  unsigned const nbr_nodes = 4;

  double const xsi[4] = {-1.0,  1.0, 1.0, -1.0 };
  double const eta[4] = {-1.0, -1.0, 1.0,  1.0 };

  for ( i = 0; i < nbr_points; ++i ) {
    for ( j = 0; j < dim; ++j ) {

      transformed_location[i*dim+j] = 0.0;

      for ( n = 0; n < nbr_nodes; ++ n ) {
	transformed_location[i*dim+j] += 0.25 
	  * ( 1 + xsi[n] * reference_location[i*dim] )
	  * ( 1 + eta[n] * reference_location[i*dim+1] ) * nodes[n*dim+j];
      }
    }
  }  
}

void quadrilateral_to_reference ( unsigned nbr_points, double * quad_node,
                                  double * reference_location,
                                  double * transformed_location ) {

  printf ( "Transformation from quad to rectangle not implemented! \n");

}

/* ------------ 2D triangle ------------- */

unsigned get_number_of_quadrature_points ( unsigned order ) {
  return nbr_gauss_points[order-1];
}

void tri_2d_locs_n_weights ( unsigned order, double * locations, double * weights ) {

  unsigned i, j;
  unsigned const nbr_nodes = 3;
  double *x, *w;

  unsigned nbr_points = get_number_of_quadrature_points (order);

  x = malloc ( 2 * nbr_points * sizeof(*x) ) ;
  w = malloc (     nbr_points * sizeof(*w) ) ;

  triangle_2d_gauss_legendre ( order, x, w );

  for ( i = 0; i < nbr_points; ++i ) {
    locations[i*nbr_nodes]   = x[i*2];                    // alpha
    locations[i*nbr_nodes+1] = x[i*2+1];                  // beta
    locations[i*nbr_nodes+2] = 1.0 - x[i*2] - x[i*2+1];   // gamma 
    weights[i] = 2.0 * w[i];
  }

  free(x);
  free(w);

}

void reference_to_triangle ( unsigned nbr_points, double * nodes,
                             double * reference_location,
                             double * transformed_location ) {
  unsigned i, j;
  unsigned const dim       = 2;
  unsigned const nbr_nodes = 3;

  for ( i = 0; i < nbr_points; ++i ) {
    for ( j = 0; j < dim; ++j ) {
      transformed_location[i*dim+j] = ( nodes[0*dim+j] - nodes[2*dim+j] ) * reference_location[i*dim]
                                    + ( nodes[1*dim+j] - nodes[2*dim+j] ) * reference_location[i*dim+1]
                                    +   nodes[2*dim+j];
    }
  }  
}


void triangle_to_reference ( unsigned nbr_points, double * nodes,
                             double * reference_location,
                             double * transformed_location ) {
  unsigned i, j;
  unsigned const dim       = 2;
  unsigned const nbr_nodes = 3;

  double detA;

  detA = ( nodes[0*dim+0] - nodes[2*dim+0] ) * ( nodes[1*dim+1] - nodes[2*dim+1] )
       - ( nodes[0*dim+1] - nodes[2*dim+1] ) * ( nodes[1*dim+0] - nodes[2*dim+0] );

  for ( i = 0; i < nbr_points; ++i ) {
    reference_location[i*dim+0] = 1.0 / detA * (
               ( nodes[1*dim+1] - nodes[2*dim+1] ) * ( transformed_location[i*dim]   - nodes[2*dim+0] )
             - ( nodes[1*dim+0] - nodes[2*dim+0] ) * ( transformed_location[i*dim+1] - nodes[2*dim+1] ) );

    reference_location[i*dim+1] = 1.0 / detA * (
             - ( nodes[0*dim+1] - nodes[2*dim+1] ) * ( transformed_location[i*dim]   - nodes[2*dim+0] )
             + ( nodes[0*dim+0] - nodes[2*dim+0] ) * ( transformed_location[i*dim+1] - nodes[2*dim+1] ) );
  }
}


