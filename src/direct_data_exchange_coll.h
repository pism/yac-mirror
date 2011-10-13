#ifndef DIRECT_DATA_EXCHANGE_COLL_H
#define DIRECT_DATA_EXCHANGE_COLL_H

#include "points.h"
#include "domain.h"

void init_direct_data_exchange_coll(struct data_exchange * exchange,
                                    struct domain * local_domain,
                                    char * remote_domain_name,
                                    struct communicator * comm,
                                    enum location data_location);
                        // this routine initialises a data exchange between two
                        // domains which have the global index range
                        // this routine is collective and assumes:
                        //   - all process in comm have one of the two domains
                        //     defined locally
                        //   - there are no parts of any of the two domains defined on a
                        //     process not contained in comm
                        //   - in constrast to init_direct_data_exchange this routine uses
                        //     less asynchronous communication an more collective ones

#endif // DIRECT_DATA_EXCHANGE_H
