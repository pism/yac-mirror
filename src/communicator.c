/**
 * @file communicator.c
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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "communicator.h"
#include "communicator_local.h"
#include "communicator_mpi.h"
#include "utils.h"

unsigned get_comm_size(struct communicator const comm) {

   if (comm.type == LOCAL)
      return get_comm_size_local(comm);
   else if (comm.type == MPI)
      return get_comm_size_mpi(comm);

   return -1;
}

unsigned get_comm_rank(struct communicator const comm) {

   if (comm.type == LOCAL)
      return get_comm_rank_local(comm);
   else if (comm.type == MPI)
      return get_comm_rank_mpi(comm);

   return -1;
}

void comm_bsend(void const * send_buffer, unsigned count,
                enum comm_data_type data_type, unsigned dest, unsigned tag,
                struct communicator * comm) {

#ifdef DEBUG
   fprintf(stderr, "communicator comm_bsend: count %d src %d dest %d, tag %d\n",
           count, get_comm_rank(*comm), dest, tag);
#endif

   switch (comm->type) {

      case LOCAL: {

         comm_bsend_local(send_buffer, count, data_type, dest, tag, comm);
         break;
      }
      case MPI: {

         comm_bsend_mpi(send_buffer, count, data_type, dest, tag, comm);
         break;
      }

   };
}

void comm_recv_callback(unsigned count, enum comm_data_type data_type,
                        unsigned source, unsigned tag,
                        struct communicator * comm, void * user_data,
                        func_recv_callback recv_callback,
                        func_recv_callback_cancel recv_callback_cancel,
                        enum message_priority priority) {

#ifdef DEBUG
   fprintf(stderr, "communicator comm_recv_callback: count %d src %d dest %d, tag %d\n",
           count, source, get_comm_rank(*comm), tag);
#endif

   if (priority < 0)
      abort_message("ERROR(comm_recv_callback): invalid priority",
                    __FILE__, __LINE__);

   switch (comm->type) {

      case LOCAL: {

         comm_recv_callback_local(count, data_type, source, tag,
                                  comm, user_data, recv_callback,
                                  recv_callback_cancel, priority);
         break;
      }
      case MPI: {

         comm_recv_callback_mpi(count, data_type, source, tag,
                                comm, user_data, recv_callback,
                                recv_callback_cancel, priority);
         break;
      }
   };
}

void comm_recv(void * recv_buffer, unsigned * count,
               enum comm_data_type data_type, unsigned source,
               unsigned tag, struct communicator * comm) {

#ifdef DEBUG
   fprintf(stderr, "communicator comm_recv: count %d src %d dest %d, tag %d\n",
           *count, source, get_comm_rank(*comm), tag);
#endif

   switch (comm->type) {

      case LOCAL: {

         comm_recv_local(recv_buffer, count, data_type, source, tag, comm);
         break;
      }
      case MPI: {

         comm_recv_mpi(recv_buffer, count, data_type, source, tag, comm);
         break;
      }
   };
}

void comm_wait(struct communicator * comm, unsigned tag) {

#ifdef DEBUG
   fprintf(stderr, "communicator comm_wait: rank %d, tag %d\n",
           get_comm_rank(*comm), tag);
#endif

   switch (comm->type) {

      case LOCAL: {

         comm_wait_local(comm, tag);
         break;
      }
      case MPI: {

         comm_wait_mpi(comm, tag);
         break;
      }
   };
}

void comm_cancel_recv(struct communicator * comm, unsigned tag) {

#ifdef DEBUG
   fprintf(stderr, "communicator comm_cancel_recv: src %d, tag %d\n",
           get_comm_rank(*comm), tag);
#endif

   switch (comm->type) {

      case LOCAL: {

         comm_cancel_recv_local(comm, tag);
         break;
      }
      case MPI: {

         comm_cancel_recv_mpi(comm, tag);
         break;
      }
   };
}

unsigned get_unique_comm_tag(struct communicator * comm, char * identifier_string) {

   unsigned tag;

   switch (comm->type) {

      case LOCAL: {

         tag = get_unique_comm_tag_local(comm, identifier_string);
         break;
      }
      case MPI: {

         tag = get_unique_comm_tag_mpi(comm, identifier_string);
         break;
      }
      default:
         abort_message ("ERROR: unsupported communicator type (get_unique_comm_tag)",
                        __FILE__, __LINE__);
         exit(EXIT_FAILURE);
   };

#ifndef DEBUG
   if (0)
#endif
      fprintf(stderr, "communicator get_unique_comm_tag: src %d, tag %d, "
                      "identifier_string %s\n",
              get_comm_rank(*comm), tag,
              (identifier_string)?identifier_string:"NULL");

   return tag;
}

void free_communicator(struct communicator * comm) {

#ifdef DEBUG
   fprintf(stderr, "communicator free_communicator: rank %d\n",
           get_comm_rank(*comm));
#endif

   switch (comm->type) {

      case LOCAL: {

         free_communicator_local(comm);
         break;
      }
      case MPI: {

         free_communicator_mpi(comm);
         break;
      }
   };
}

void comm_allgather(void * send_buffer, unsigned send_count,
                    void * recv_buffer, unsigned recv_count, 
                    enum comm_data_type data_type, struct communicator * comm) {

#ifdef DEBUG
   fprintf(stderr, "communicator comm_allgather: src %d\n",
           get_comm_rank(*comm));
#endif

   switch (comm->type) {

      case LOCAL: {

         abort_message ( "ERROR: not implemented.", __FILE__, __LINE__ );
         break;
      }
      case MPI: {

         comm_allgather_mpi(send_buffer, send_count, recv_buffer, recv_count,
                            data_type, comm);
         break;
      }
   };
}

void comm_allgatherv(void * send_buffer, unsigned send_count,
                     void * recv_buffer, unsigned * recv_counts, 
                     enum comm_data_type data_type, struct communicator * comm){

#ifdef DEBUG
   fprintf(stderr, "communicator comm_allgatherv: src %d\n",
           get_comm_rank(*comm));
#endif

   switch (comm->type) {

      case LOCAL: {

         abort_message ( "ERROR: not implemented.", __FILE__, __LINE__ );
         break;
      }
      case MPI: {

         comm_allgatherv_mpi(send_buffer, send_count, recv_buffer, recv_counts,
                             data_type, comm);
         break;
      }
   };
}

void comm_dup(struct communicator comm,
              struct communicator * new_comm) {

#ifdef DEBUG
   fprintf(stderr, "communicator comm_dup: src %d \n",
           get_comm_rank(comm));
#endif

   switch (comm.type) {

      case LOCAL: {

         abort_message ( "ERROR: not implemented.", __FILE__, __LINE__ );
         break;
      }
      case MPI: {

         comm_dup_mpi(comm, new_comm);
         break;
      }
   };
}

void comm_split(struct communicator comm, int color, int key,
                struct communicator * new_comm) {

#ifdef DEBUG
   fprintf(stderr, "communicator comm_split: rank %d, color %d, key %d\n",
           get_comm_rank(comm), color, key);
#endif

   switch (comm.type) {

      case LOCAL: {

         abort_message ( "ERROR: comm_split must not be called in non-MPI cases!", __FILE__, __LINE__ );
         break;
      }
      case MPI: {

         comm_split_mpi(comm, color, key, new_comm);
         break;
      }
   };
}

void comm_split_intercomm(struct communicator comm, int group,
                          struct communicator * new_comm,
                          unsigned * local_group_ranks,
                          unsigned * remote_group_ranks) {

#ifdef DEBUG
   fprintf(stderr, "communicator comm_split_intercomm: rank %d, group %d\n",
           get_comm_rank(comm), group);
#endif

   switch (comm.type) {

      case LOCAL: {

         abort_message ( "ERROR: not implemented.", __FILE__, __LINE__ );
         break;
      }
      case MPI: {

         comm_split_intercomm_mpi(comm, group, new_comm, local_group_ranks,
                                  remote_group_ranks);
         break;
      }
   };
}

unsigned get_comm_remote_size(struct communicator const comm) {

   if (comm.type == LOCAL)
      abort_message ( "ERROR: not implemented.", __FILE__, __LINE__ );
   else if (comm.type == MPI)
      return get_comm_remote_size_mpi(comm);

   return -1;
}

void comm_abort(struct communicator comm) {

   switch (comm.type) {

      case LOCAL: {

         comm_abort_local(comm);
         break;
      }
      case MPI: {

         comm_abort_mpi(comm);
         break;
      }
   };
}

int comm_pack_size(int count, enum comm_data_type type, struct communicator comm) {

   switch (comm.type) {

      case LOCAL:
         return comm_pack_size_local(count, type, comm);
      case MPI:
         return comm_pack_size_mpi(count, type, comm);
      default:
         return -1;
   };
}

void comm_pack(void * in_buffer, int in_count, enum comm_data_type type,
               void * out_buffer, int out_buffer_size, int * position,
               struct communicator comm) {

   switch (comm.type) {

      case LOCAL: {

         comm_pack_local(in_buffer, in_count, type, out_buffer, out_buffer_size,
                         position, comm);
         break;
      }
      case MPI: {

         comm_pack_mpi(in_buffer, in_count, type, out_buffer, out_buffer_size,
                       position, comm);
         break;
      }
   };
}

void comm_unpack(void * in_buffer, int in_count, int * position,
                 void * out_buffer, int out_buffer_size, enum comm_data_type type,
                 struct communicator comm) {

   switch (comm.type) {

      case LOCAL: {

         comm_unpack_local(in_buffer, in_count, position, out_buffer,
                           out_buffer_size, type, comm);
         break;
      }
      case MPI: {

         comm_unpack_mpi(in_buffer, in_count, position, out_buffer,
                         out_buffer_size, type, comm);
         break;
      }
   };
}

void comm_translate_ranks(struct communicator comm_a, struct communicator comm_b,
                          unsigned * ranks) {

   if (comm_a.type != comm_b.type)
      abort_message ("ERROR: communicators are of different type.",
                     __FILE__, __LINE__);

   switch (comm_a.type) {

      case LOCAL: {

         comm_translate_ranks_local(comm_a, comm_b, ranks);
         break;
      }
      case MPI: {

         comm_translate_ranks_mpi(comm_a, comm_b, ranks);
         break;
      }
   };
}

void comm_finalize(enum comm_type type) {

#ifdef DEBUG
   fprintf(stderr, "communicator comm_finalize\n");
#endif

   switch (type) {

      case LOCAL: {

         comm_finalize_local();
         break;
      }
      case MPI: {

         comm_finalize_mpi();
         break;
      }
   };
}
