/**
 * @file load_balancer.h
 * @brief methods for balancing load within a communicator
 *
 * @copyright Copyright  (C)  2015 Moritz Hanke <hanke@dkrz.de>
 *
 * @version 1.0
 * @author Moritz Hanke <hanke@dkrz.de>
 */
/*
 * Keywords:
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler <rene.redler@mpimet.mpg.de>
 * URL: https://doc.redmine.dkrz.de/YAC/html/index.html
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

#ifndef LOAD_BALANCER_H
#define LOAD_BALANCER_H

#include <stdlib.h>

#include "communicator.h"

/** \example test_load_balancer.c
 * This shows how to use the load balancing functionality
 */

struct yac_balance_load_handle;

typedef void (*yac_process_data_package_callback)(void * data,
                                                  unsigned data_size,
                                                  void * result,
                                                  unsigned result_size,
                                                  void * user_data);
typedef void (*yac_finish_processing_callback)
  (void * results, void * user_data);

/**
 * distributes given load among all processes of in comm
 * @param[in] num_data_packages number of data packages this process will
 *                              provide to the call of
 *                              process_data_package_callback
 * @param[in] data_package_size size in byte for each data package
 * @param[in] result_size       size in byte for each result of the processing
 *                              of each data package
 * @param[in] in_data           data to be processed
 * @param[in] user_data         pointer that is passed to
 *                              process_data_package_callback
 * @param[in] process_data_package_callback callback routine that is called in
 *                                          order to process a data package
 * @param[in] finish_callback   callback routine that is called once the local
 *                              data has been successfully processed
 * @param[in] comm              communicator the contains all processes that
 *                              take part in the load redistribution
 * @param[in] load_name         name of the load
 * @returns handle to the load balance operation
 *
 * \remarks this routine needs to be called on all processes in comm, even if
 *          the local process has no data
 * \remarks load_name has to be identical on all processes
 * \remarks each call to yac_balance_load to have a unique load name
 * \remarks the result of the processing of the local data is passed to the
 *          finish callback routine; the result array is automatically
 *          deallocated once the finish_callback returns
 * \remarks finish_callback can be NULL
 * \remarks the handle returned by this routine needs to be deallocated by
 *          \ref yac_balance_load_finish
 */
struct yac_balance_load_handle *
yac_balance_load(unsigned num_data_packages,
                 unsigned * data_package_size,
                 unsigned * result_size,
                 void * in_data,
                 void * user_data,
                 yac_process_data_package_callback
                   process_data_package_callback,
                 yac_finish_processing_callback finish_callback,
                 struct communicator * comm,
                 char const * load_name);

/**
 * ensures that all data passed to \ref yac_balance_load has been processed and
 * that finish_callback (see \ref yac_balance_load) has been called
 * @param[in] load_handle handle returned by yac_balance_load
 * \remark this needs to be called for all processes in comm (see
 *         \ref yac_balance_load), even if the local process has no data
 * \remark handle is deallocated by this routine
 **/
void yac_balance_load_finish(struct yac_balance_load_handle * load_handle);

#endif //LOAD_BALANCER_H
