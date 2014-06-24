/**
 * @file data_exchange.h
 * @brief Structs and interfaces to handle the exchange of data
 *
 * Routines for exchanging data between an arbitrary set of processes. Usually data
 * are preceded by a header message followed by the actual data. The exchange routines
 * support the exchange of one or more one-dimensional data arrays. Data is exchanged by
 * put and get operations.
 *
 * A data_exchange data structure can be initialised by \ref init_direct_data_exchange ,
 * \ref init_direct_data_exchange_coll or \ref init_halo_data_exchange.
 *
 * A 2D data exchange is done via the following routines:
 * - \ref exchange_data_put
 * - \ref exchange_data_get
 * - \ref exchange_data_get_async
 * The dimensions are usually used as follows: \n
 *    data[subdomain index][data point index]
 *
 * A bundled 2D data exchange is done via the following routines (the exchange is performed identically for each element of the collection):
 * - \ref exchange_data_collection_put
 * - \ref exchange_data_collection_get
 * - \ref exchange_data_collection_get_async
 * The dimensions are usually used as follows: \n
 *    data[collection index][subdomain index][data point index]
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

#ifndef DATA_EXCHANGE_H
#define DATA_EXCHANGE_H

/** \example test_data_exchange.c
 * These are some examples on how to work with struct data_exchange.
 */

#include "communicator.h"

/**
 * defines the exchange between the local and one remote process
 */
struct exchange_data {

   struct dep_list recv_points_per_subdomain; //!<  contains for each block the local indices
                                              //!<  of the points received, which are going
                                              //!< to be received
   struct dep_list send_points_per_subdomain; //!<  contains for each block the local indices
                                              //!<  of points that need to be sent
   unsigned * send_buffer_position; //!<  contains the position in the send buffer for each
                                    //!<  point being sent
   unsigned * recv_buffer_position; //!<  contains the position in the receive buffer for each
                                    //!<  point being received
};

/**
 * tags being used
 */
struct exchange_tags {

   unsigned send_header;
   unsigned recv_header;
   unsigned send_data;
   unsigned recv_data;
};

/**
 * Contains pointers to callback routines that need to be called in case
 * \ref enddef_data_exchange or \ref free_data_exchange is called.
 * This can be set by routine or module that generated the respective 
 * \ref data_exchange structure.
 */
struct child {

   void (*child_enddef_callback)(void * data_exchange); //!< routine to be called in case
                                                        //!< \ref enddef_data_exchange is called
   void (*child_free_callback)(void * data_exchange); //!< routine to be called in case
                                                      //!< \ref free_data_exchange is called
   void * child_data; //!< currently unused
};

/**
 * defines the data exchange between the local process and all other processes in the
 * communicator.
 *
 * \remark data_exchange object can be generated for example by \ref init_direct_data_exchange , \ref init_direct_data_exchange_coll or \ref init_halo_data_exchange
 */
struct data_exchange {

   struct exchange_data * data; //!< contains for each rank in comm the points that are to
                                //!< be sent and received to/from the respective process
   struct communicator * comm;  //!< communication in which the exchange will take place
   struct exchange_tags tags;   //!< tags to be used for the exchange
   struct child child;          //!< contains callback routines
};

/** \brief finishes definition of a data_exchange object
 *
 * This routine needs to be called in order to ensure that the respective data_exchange
 * is fully generated.
 *
 * @param[in] exchange          data_exchange object whose definition phase it to be completed
 */

void enddef_data_exchange(struct data_exchange * exchange);

/**
 * sends data asynchronously
 *
 * @param[in] exchange data_exchange that defines to which processes which data needs to be sent
 * @param[in] data the data which is to be sent
 */
void exchange_data_put(struct data_exchange exchange, double ** data);

/**
 * receives data (routine is blocks until all data is received)
 *
 * @param[in] exchange data_exchange that defines to which processes which data needs to be sent
 * @param[out] data arrays into which the received data is to be written
 */
void exchange_data_get(struct data_exchange exchange, double ** data);

/**
 * receives data asynchronously \n
 * a call to \ref exchange_data_sync is required, to ensure that all data is received
 *
 * @param[in] exchange data_exchange that defines to which processes which data needs to be sent
 * @param[out] data arrays into which the received data is to be written
 */
void exchange_data_get_async(struct data_exchange exchange, double ** data);

/**
 * sends data asynchronously
 *
 * @param[in] exchange data_exchange that defines to which processes which data needs to be sent
 * @param[in] collection_size size of the collection
 * @param[in] data the data which is to be sent
 */
void exchange_data_collection_put(struct data_exchange exchange, unsigned collection_size, double *** data);

/**
 * receives data (routine is blocks until all data is received)
 *
 * @param[in] exchange data_exchange that defines to which processes which data needs to be sent
 * @param[in] collection_size size of the collection
 * @param[out] data arrays into which the received data is to be written
 */
void exchange_data_collection_get(struct data_exchange exchange, unsigned collection_size, double *** data);

/**
 * receives data asynchronously \n
 * a call to \ref exchange_data_sync is required, to ensure that all data is received
 *
 * @param[in] exchange data_exchange that defines to which processes which data needs to be sent
 * @param[in] collection_size size of the collection
 * @param[out] data arrays into which the received data is to be written
 */
void exchange_data_collection_get_async(struct data_exchange exchange, unsigned collection_size, double *** data);

/**
 * blocks until all previous asynchronous receives initiated \ref exchange_data_get_async
 * and \ref exchange_data_collection_get_async are completed.
 *
 * @param[in] exchange data_exchange object
 */
void exchange_data_sync(struct data_exchange exchange);


/**
 * frees internally allocated memory used for the data exchange
 */
void free_data_exchange(struct data_exchange * exchange);

/**
 * initialises a data_exchange data structure \n
 * this routine is supposed to be called by other routines like
 * \ref init_direct_data_exchange that generate the actual exchange_data
 * 
 * @param[in] exchange          data and communication metadata to be exchanged
 * @param[in] comm              communicator in which the data exchange will take place
 * @param[in] local_domain_name identifier for the local domain (provided by the user | local model component)
 * @param[in] remote_domain_name identifier for the remote domain (provided by the user | remote model component)
 * @param[in] child_enddef_callback specifies the enddef routine that is called by \ref enddef_data_exchange
 * @param[in] child_free_callback specifies the free routine that is called by \ref free_data_exchange
 * @param[in] child_data currently unused
 */
void init_data_exchange(struct data_exchange * exchange, struct communicator * comm,
                        char * local_domain_name, char * remote_domain_name,
                        void (*child_enddef_callback)(void * data_exchange),
                        void (*child_free_callback)(void * data_exchange),
                        void * child_data);

#endif
