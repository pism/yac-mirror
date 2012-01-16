#ifndef HALO_DATA_EXCHANGE_H
#define HALO_DATA_EXCHANGE_H

/** \file halo_data_exchange.h
  * \brief Intialisation for the halo exchange in a domain
  *
  *        Sets the data_exchange structures for the halo exchange in domain.
  *        This initialisation is automatically called by the routine init_domain.
  *        enddef_domain does the required call to enddef_data_exchange.
  *
  * @param[in]  domain           identifier for the domain
  * @param[in]  data_location    location of data [EDGE|CELL|CENTER]
  *
 **/

#include "data_exchange.h"
#include "domain.h"

void init_halo_data_exchange(struct domain * domain,
                             enum location data_location);

#endif // HALO_DATA_EXCHANGE_H
