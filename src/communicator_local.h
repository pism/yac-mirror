#ifndef COMMUNICATOR_LOCAL_H
#define COMMUNICATOR_LOCAL_H

#include "communicator.h"

/** \example test_communicator_local.c
 * These are some examples on how to work with a local communicator.
 */

/** \file communicator_local.h
  * \brief routines for using of local communicators
  *
  * Local communicators are mainly used for testing and debugging purposes. They allow the
  * simulation of a parallel application within a serial program.
 **/

void init_local_comm(struct communicator * comm);
void init_named_local_comm(struct communicator * comm, char const * name);
   // name local comm is a special communicator, which is necessary because comm splitting
   // is problematic for local comms
unsigned get_comm_size_local(struct communicator const comm);
unsigned get_comm_rank_local(struct communicator const comm);
void comm_bsend_local(void const * send_buffer, unsigned count,
                      enum comm_data_type data_type, unsigned dest,
                      unsigned tag, struct communicator * comm);
void comm_recv_callback_local(unsigned count, enum comm_data_type data_type,
                              unsigned source, unsigned tag,
                              struct communicator * comm, void * user_data,
                              func_recv_callback recv_callback,
                              func_recv_callback_cancel recv_callback_cancel);
void comm_recv_local(void * recv_buffer, unsigned * count,
                     enum comm_data_type data_type, unsigned source,
                     unsigned tag, struct communicator * comm);
void comm_wait_local(struct communicator * comm, unsigned tag);
void comm_cancel_recv_local(struct communicator * comm, unsigned tag);
unsigned get_unique_comm_tag_local(struct communicator * comm, char * identifier_string);
void comm_abort_local(struct communicator comm);
void free_communicator_local(struct communicator * comm);
int comm_pack_size_local(int count, enum comm_data_type type, struct communicator comm);
void comm_pack_local(void * in_buffer, int in_count, enum comm_data_type type,
                     void * out_buffer, int out_buffer_size, int * position,
                     struct communicator comm);
void comm_unpack_local(void * in_buffer, int in_size, int * position,
                       void * out_buffer, int out_count, enum comm_data_type type,
                       struct communicator comm);
void comm_finalize_local();
#endif // COMMUNICATOR_LOCAL_H
