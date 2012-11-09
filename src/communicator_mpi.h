#ifndef COMMUNICATOR_MPI_H
#define COMMUNICATOR_MPI_H

/** \example test_communicator_mpi.c
 * These are some examples on how to work with a mpi communicator.
 */

/** \file communicator_mpi.h
  * \brief routines for using of mpi communicators
  *
  * Pendent to communicator_local, but for running parallel programms.
  *
  *
  * \remark comm_split_mpi interpretes negative colors as MPI_UNDEFINED.
  *         Thus, processes calling comm_split with negative colors
  *         will receive the equivalent to MPI_COMM_NULL .
 **/

#include "communicator.h"
#ifdef USE_MPI
#include <mpi.h>
MPI_Comm get_comm_mpi(struct communicator const comm);
#endif
void init_mpi_comm(struct communicator * comm);
unsigned get_comm_size_mpi(struct communicator const comm);
unsigned get_comm_rank_mpi(struct communicator const comm);
void comm_bsend_mpi(void const * send_buffer, unsigned count,
                    enum comm_data_type data_type, unsigned dest,
                    unsigned tag, struct communicator * comm);
void comm_recv_callback_mpi(unsigned count, enum comm_data_type data_type,
                            unsigned source, unsigned tag,
                            struct communicator * comm, void * user_data,
                            func_recv_callback recv_callback,
                            func_recv_callback_cancel recv_callback_cancel);
void comm_recv_mpi(void * recv_buffer, unsigned * count,
                   enum comm_data_type data_type, unsigned source,
                   unsigned tag, struct communicator * comm);
void comm_wait_mpi(struct communicator * comm, unsigned tag);
void comm_cancel_recv_mpi(struct communicator * comm, unsigned tag);
unsigned get_unique_comm_tag_mpi(struct communicator * comm, char * identifier_string);
void comm_allgather_mpi(void * send_buffer, unsigned send_count,
                        void * recv_buffer, unsigned recv_count, 
                        enum comm_data_type data_type,
                        struct communicator * comm);
void comm_allgatherv_mpi(void * send_buffer, unsigned send_count,
                         void * recv_buffer, unsigned * recv_counts, 
                         enum comm_data_type data_type, struct communicator * comm);
void comm_dup_mpi(struct communicator comm,
                  struct communicator * new_comm);
void comm_split_mpi(struct communicator comm, int color, int key,
                    struct communicator * new_comm);
void comm_split_intercomm_mpi(struct communicator comm, int group,
                              struct communicator * new_comm,
                              unsigned * local_group_ranks,
                              unsigned * remote_group_ranks);
unsigned get_comm_remote_size_mpi(struct communicator const comm);
void comm_abort_mpi(struct communicator comm);
void free_communicator_mpi(struct communicator * comm);
int comm_pack_size_mpi(int count, enum comm_data_type type, struct communicator comm);
void comm_pack_mpi(void * in_buffer, int in_count, enum comm_data_type type,
                     void * out_buffer, int out_buffer_size, int * position,
                     struct communicator comm);
void comm_unpack_mpi(void * in_buffer, int in_size, int * position,
                       void * out_buffer, int out_count, enum comm_data_type type,
                       struct communicator comm);
void comm_finalize_mpi();
#endif // COMMUNICATOR_MPI_H
