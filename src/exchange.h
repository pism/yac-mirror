#ifndef EXCHANGE_H
#define EXCHANGE_H

/** \file exchange.h
  * \brief C user interface for the data exchange
  *
  * Abstract send and receive routines which hide the interpolation and communication from the user.
  * 
 **/


int yac_put ( int const field_id,
	      int const nbr_hor_points,
	      int const nbr_vrt_bundles,
	      double *send_field );

int yac_get ( int const field_id,
       	      int const nbr_hor_points,
	      int const nbr_vrt_bundles,
       	      double *recv_field,
       	      int    *info );

#endif
