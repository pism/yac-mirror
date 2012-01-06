#ifndef DIRECT_DATA_EXCHANGE_H
#define DIRECT_DATA_EXCHANGE_H

/** \example test_data_exchange_direct.c
 * These are some examples on how to do an index based direct data exchange.
 */

/** \file direct_data_exchange.h
  * \brief Direct data exchange between two domains
  *
  *        Special initialissation for direct data exchange in preparation for
  *        calling the genric data_exchange routine.
  * 
 **/


#include "points.h"
#include "domain.h"

/** 
 *  This routine initialises a data exchange between two domains which have the global index range
 *
 *  The routine is collective and assumes that
 *  - all process in comm have one of the two domains defined locally
 *  - there are no parts of any of the two domains defined on a process not contained in comm
 *
 * @param[out] exchange            data and metadata to be exchanged
 * @param[in]  local_domain        identifier for the local domain
 * @param[in]  remote_domain_name  identifier for the remote domain
 * @param[in]  comm                local of mpi communicator
 * @param[in]  data_location       location of data [EDGE|CELL|CENTER]
 *
 */

void init_direct_data_exchange(struct data_exchange * exchange,
                               struct domain * local_domain,
                               char * remote_domain_name,
                               struct communicator * comm,
                               enum location data_location);

#endif // DIRECT_DATA_EXCHANGE_H
