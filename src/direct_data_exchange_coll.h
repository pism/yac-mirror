#ifndef DIRECT_DATA_EXCHANGE_COLL_H
#define DIRECT_DATA_EXCHANGE_COLL_H

#include "points.h"
#include "domain.h"

/** \example test_data_exchange_direct_coll.c
 * These are some examples on how to do an index based collective direct data exchange.
 */

/** \file direct_data_exchange_coll.h
 *  \brief Direct data exchange between two domains (collective over all participating proceses) 
 *
 *  Special initialisation for direct data exchange in preparation for
 *  calling the generic data_exchange routine.
 * 
 *  This routine initialises a data exchange between two
 *  domains which have the global index range.
 *
 *  This routine is collective and assumes:
 *   - all process in comm have one of the two domains
 *     defined locally
 *   - there are no parts of any of the two domains defined on a
 *     process not contained in comm
 *   - in contrast to init_direct_data_exchange this routine uses
 *     less asynchronous communication an more collective ones
 *
 * @param[out] exchange            data and metadata to be exchanged
 * @param[in]  local_domain        identifier for the local domain
 * @param[in]  remote_domain_name  identifier for the remote domain
 * @param[in]  comm                local of mpi communicator
 * @param[in]  data_location       location of data [EDGE|CELL|CENTER]
 *
 */
void init_direct_data_exchange_coll(struct data_exchange * exchange,
                                    struct domain * local_domain,
                                    char * remote_domain_name,
                                    struct communicator * comm,
                                    enum location data_location);

#endif // DIRECT_DATA_EXCHANGE_H
