/**
 * @file halo_data_exchange.h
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

#ifndef HALO_DATA_EXCHANGE_H
#define HALO_DATA_EXCHANGE_H

#include "data_exchange.h"
#include "domain.h"

/**
  * \brief Intialisation for the halo exchange in a domain
  * Sets the data_exchange structures for the halo exchange in domain.
  * This initialisation is automatically called by the routine init_domain.
  * enddef_domain does the required call to enddef_data_exchange.
  *
  * @param[in]  domain           identifier for the domain
  * @param[in]  data_location    location of data [EDGE|CELL|CENTER]
  *
 **/
void init_halo_data_exchange(struct domain * domain,
                             enum location data_location);

#endif // HALO_DATA_EXCHANGE_H
