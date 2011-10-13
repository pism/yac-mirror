#ifndef COMMUNICATOR_H
#define COMMUNICATOR_H

#include "utils.h"

#define COMM_ANYSOURCE (-1)

enum comm_data_type {

   COMM_UINT,
   COMM_DBLE,
   COMM_INT,
};

enum comm_type {

   MPI,
   LOCAL, // a communicator for a set up with only one process
          // mainly used for testing

};

struct comm_message {

   void * buffer;
   enum comm_data_type type;
   unsigned count;
   unsigned tag;
   unsigned dst_rank;
   unsigned src_rank;
};

struct communicator {

   enum comm_type type;

   void * derived_type_data;
};

typedef void (*func_recv_callback) (struct communicator *, struct comm_message, void *);
                           // communicator, message, user_data
typedef void (*func_recv_callback_cancel) (struct communicator *, void *);
                           // communicator, user_data

void free_communicator(struct communicator * comm);

unsigned get_comm_size(struct communicator const comm);
unsigned get_comm_rank(struct communicator const comm);

void comm_bsend(void const * send_buffer, unsigned count, enum comm_data_type data_type,
                unsigned dest, unsigned tag, struct communicator * comm);

void comm_recv_callback(unsigned count, enum comm_data_type data_type,
                        unsigned source, unsigned tag,
                        struct communicator * comm, void * user_data,
                        func_recv_callback recv_callback,
                        func_recv_callback_cancel recv_callback_cancel);

void comm_recv(void * recv_buffer, unsigned * count,
               enum comm_data_type data_type, unsigned source,
               unsigned tag, struct communicator * comm);

void comm_wait(struct communicator * comm, unsigned tag);

void comm_cancel_recv(struct communicator * comm, unsigned tag);

void comm_allgather(void * send_buffer, unsigned send_count,
                    void * recv_buffer, unsigned recv_count, 
                    enum comm_data_type data_type, struct communicator * comm);

void comm_allgatherv(void * send_buffer, unsigned send_count,
                     void * recv_buffer, unsigned * recv_counts, 
                     enum comm_data_type data_type, struct communicator * comm);

void comm_split(struct communicator comm, int color, int key,
                struct communicator * new_comm);

void comm_abort(struct communicator comm);

unsigned get_unique_comm_tag(struct communicator comm, char * identifier_string);

void comm_finalize(enum comm_type type);

#endif // COMMUNICATOR_H
