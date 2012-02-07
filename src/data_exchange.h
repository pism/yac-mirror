#ifndef DATA_EXCHANGE_H
#define DATA_EXCHANGE_H

/** \example test_data_exchange.c
 * These are some examples on how to work with struct data_exchange.
 */

/** \file data_exchange.h
  * \brief Structs and interfaces to handle the exchange of data
  *
  * Routines for exchanging data between any two processes. Usually data
  * are preceded by a header message followed by the data. The exchange routines
  * support the sending of one-dimensional data (over the the interpolation is
  * performed and two-dimensional data (bundles) where the second dimension can
  * be the number of vertical levels or the number of bundles.
  * 
 **/

#include "communicator.h"

struct exchange_data {

   struct dep_list recv_points_per_subdomain; //!<  contains for each block the local indices
                                              //!<  of the points received in a halo update
                                              //!<  operation
   struct dep_list send_points_per_subdomain; //!<  contains for each block the local indices
                                              //!<  that need to be sent in a halo update
                                              //!<  operation
   unsigned * send_buffer_position; //!<  contains the position in the send buffer for each
                                    //!<  halo point being send in a halo update operation
   unsigned * recv_buffer_position; //!<  contains the position in the receive buffer for each
                                    //!<  halo point being send in a halo update operation
};

struct exchange_tags {

   unsigned send_header;
   unsigned recv_header;
   unsigned send_data;
   unsigned recv_data;
};

struct child {

   void (*child_enddef_callback)(void * data_exchange);
   void (*child_free_callback)(void * data_exchange);
   void * child_data;
};

struct data_exchange {

   struct exchange_data * data;
   struct communicator * comm;
   struct exchange_tags tags;
   struct child child;
};

/** \brief copy data to prepare the exchange
 *
 * @param[in] exchange          data and communication metadata to be exchanged
 */

void enddef_data_exchange(struct data_exchange * exchange);

/** \brief 2D data exchange routines
 * 
 * - double ** data => data[i][j] => is the j-th data point of the i-th subdomain
 * - i -> subdomains
 * - j -> data point index
 */
void exchange_data_put(struct data_exchange exchange, double ** data);
void exchange_data_get(struct data_exchange exchange, double ** data);
void exchange_data_get_async(struct data_exchange exchange, double ** data);

/** \brief 2D bundled data exchange routines
 *
 * - double *** data => data[i][j][k]
 * - i -> bundle index
 * - j -> subdomains
 * - k -> data point index
 */
void exchange_data_bundle_put(struct data_exchange exchange, unsigned bundle_size, double *** data);
void exchange_data_bundle_get(struct data_exchange exchange, unsigned bundle_size, double *** data);
void exchange_data_bundle_get_async(struct data_exchange exchange, unsigned bundle_size, double *** data);

/** \brief synchronisation of the data exchange
 * 
 */
void exchange_data_sync(struct data_exchange exchange);


/** \brief free memory used for the data exchange
 * 
 */
void free_data_exchange(struct data_exchange * exchange);

/** \brief initialisation of the data exchange
 * 
 * @param[in] exchange          data and communication metadata to be exchanged
 * @param[in] comm              (MPI) communicator
 * @param[in] local_domain_name identifier for the local domain (provided by the user | local model component)
 * @param[in] remote_domain_name identifier for the remote domain (provided by the user | remote model component)
 * @param[in] child_enddef_callback specifes the enddef routine that is called by \ref enddef_data_exchange
 * @param[in] child_free_callback specifies the free routine that is called by \ref free_data_exchange
 * @param[in] child_data
 */
void init_data_exchange(struct data_exchange * exchange, struct communicator * comm,
                        char * local_domain_name, char * remote_domain_name,
                        void (*child_enddef_callback)(void * data_exchange),
                        void (*child_free_callback)(void * data_exchange),
                        void * child_data);

#endif
