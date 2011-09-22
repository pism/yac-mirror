#ifndef HALO_DATA_EXCHANGE_H
#define HALO_DATA_EXCHANGE_H

#include "data_exchange.h"
#include "domain.h"

// sets the data_exchange structures for the halo exchange in domain
// this initialisation is automatically called by the routine init_domain
// enddef_domain does the required call to enddef_data_exchange
void init_halo_data_exchange(struct domain * domain,
                             enum location data_location);

#endif // HALO_DATA_EXCHANGE_H
