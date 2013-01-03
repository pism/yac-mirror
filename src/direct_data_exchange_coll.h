/**
 * @file direct_data_exchange_coll.h
 * @brief Direct data exchange between two domains (collective over all participating proceses) 
 *
 * Special initialisation for direct data exchange in preparation for
 * calling the generic data_exchange routine.
 *
 * @copyright Copyright  (C)  2013 Moritz Hanke <hanke@dkrz.de>
 *                                 Rene Redler <rene.redler@mpimet.mpg.de>
 *
 * @version 1.0
 * @author Moritz Hanke <hanke@dkrz.de>
 *         Rene Redler <rene.redler@mpimet.mpg.de>
 */
/*
 * Keywords:
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler <rene.redler@mpimet.mpg.de>
 * URL: https://redmine.dkrz.de/doc/YAC/html/index.html
 *
 * This file is part of YAC.
 *
 * YAC is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * YAC is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with YAC.  If not, see <http://www.gnu.org/licenses/gpl.txt>.
 */

#ifndef DIRECT_DATA_EXCHANGE_COLL_H
#define DIRECT_DATA_EXCHANGE_COLL_H

#include "points.h"
#include "domain.h"

/** \example test_data_exchange_direct_coll.c
 * These are some examples on how to do an index based collective direct data exchange.
 */

/**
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
