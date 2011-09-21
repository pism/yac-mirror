#ifndef HALO_DATA_EXCHANGE_H
#define HALO_DATA_EXCHANGE_H

#include "data_exchange.h"
#include "domain.h"

void init_halo_data_exchange(struct domain * domain,
                             enum location data_location);

#endif // HALO_DATA_EXCHANGE_H
