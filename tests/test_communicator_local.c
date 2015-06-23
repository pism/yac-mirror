/**
 * @file test_communicator_local.c
 *
 * @copyright Copyright  (C)  2013 DKRZ, MPI-M
 *
 * @version 1.0
 *
 * @author Moritz Hanke <hanke@dkrz.de>
 *         Rene Redler  <rene.redler@mpimet.mpg.de>
 *
 */
/*
 * Keywords:
 *
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler  <rene.redler@mpimet.mpg.de>
 *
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
 *
 */

#include <stdlib.h>
#include <stdio.h>

#include "tests.h"

#include "communicator.h"
#include "communicator_local.h"

unsigned num_errors = 0;
unsigned num_received_messages = 0;
unsigned num_canceled_messages = 0;

// callback functions passed to comm_recv_callback
void recv_callback(struct communicator * comm, struct comm_message message, void * orig_data);
void recv_callback_cancel(struct communicator * comm, void * orig_data);

int main (void) {

   { // tests with a single local rank
      struct communicator * comm;
      struct communicator * child_comm;

      comm = yac_local_comm_new();
      child_comm = yac_named_local_comm_new(comm, "child");

      { // tests the size of the communicator
         if (yac_get_comm_size(comm) != 1)
            PUT_ERR("error in get_comm_size\n")
      }

      {
        struct communicator * test_comm =
          yac_named_local_comm_new(comm, "get_unique_comm_tag_local_blank_test");

        yac_get_unique_comm_tag(test_comm, NULL);
        yac_get_unique_comm_tag(test_comm, NULL);

        yac_free_communicator(test_comm);
      }

      { // the unique id generation
         unsigned ids[3];

         ids[0] = yac_get_unique_comm_tag(comm, "corner");
         ids[1] = yac_get_unique_comm_tag(comm, "cell");
         ids[2] = yac_get_unique_comm_tag(comm, "edge");

         if (ids[0] == ids[1] || ids[0] == ids[2] || ids[1] == ids[2])
            PUT_ERR("error in get_unique_comm_tag\n")

         unsigned tag;

         tag = yac_get_unique_comm_tag(comm, "corner");

         if (tag != ids[0])
            PUT_ERR("error in get_unique_comm_tag\n")

         unsigned ids_2[3];

         ids_2[0] = yac_get_unique_comm_tag(comm, NULL);
         ids_2[1] = yac_get_unique_comm_tag(comm, NULL);
         ids_2[2] = yac_get_unique_comm_tag(comm, NULL);

         if (ids_2[0] == ids_2[1] || ids_2[0] == ids_2[2] || ids_2[1] == ids_2[2])
            PUT_ERR("error in get_unique_comm_tag\n")

         for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3; ++j)
               if (ids[i] == ids_2[j])
                  PUT_ERR("error in get_unique_comm_tag\n")
      }

      { // tests sending of data (first send then recv)

         unsigned send_data[4] = {0,1,2,3};

         num_received_messages = 0;

         yac_comm_bsend(send_data, 4, COMM_UINT, 0, 0, comm);

         yac_comm_recv_callback(4, COMM_UINT, 0, 0, comm, send_data,
                                recv_callback, NULL, MSG_PRIO_HIGH);

         yac_comm_wait(comm, 0);

         if (num_received_messages != 1)
            PUT_ERR("error in comm_recv_callback\n")
      }

      { // test sending of data (first recv then send)

         unsigned send_data[4] = {0,1,2,3};

         num_received_messages = 0;

         yac_comm_recv_callback(4, COMM_UINT, 0, 0, comm, send_data,
                                recv_callback, NULL, MSG_PRIO_HIGH);

         yac_comm_bsend(send_data, 4, COMM_UINT, 0, 0, comm);

         yac_comm_wait(comm, 0);

         if (num_received_messages != 1)
            PUT_ERR("error in comm_recv_callback\n")
      }

      { // test sending of two data packages (first send then recv)

         unsigned send_data[2][4] = {{0,1,2,3}, {3,2,1,0}};

         num_received_messages = 0;

         yac_comm_bsend(send_data[0], 4, COMM_UINT, 0, 0, comm);
         yac_comm_bsend(send_data[1], 4, COMM_UINT, 0, 0, comm);

         yac_comm_recv_callback(4, COMM_UINT, 0, 0, comm, send_data[0],
                                recv_callback, NULL, MSG_PRIO_HIGH);
         yac_comm_recv_callback(4, COMM_UINT, 0, 0, comm, send_data[1],
                                recv_callback, NULL, MSG_PRIO_HIGH);

         yac_comm_wait(comm, 0);

         if (num_received_messages != 2)
            PUT_ERR("error in comm_recv_callback\n")
      }

      { // test sending of two data packages (first recv then send)

         unsigned send_data[2][4] = {{0,1,2,3}, {3,2,1,0}};

         num_received_messages = 0;

         yac_comm_recv_callback(4, COMM_UINT, 0, 0, comm, send_data[0],
                                recv_callback, NULL, MSG_PRIO_HIGH);
         yac_comm_recv_callback(4, COMM_UINT, 0, 0, comm, send_data[1],
                                recv_callback, NULL, MSG_PRIO_HIGH);

         yac_comm_bsend(send_data[0], 4, COMM_UINT, 0, 0, comm);
         yac_comm_bsend(send_data[1], 4, COMM_UINT, 0, 0, comm);

         yac_comm_wait(comm, 0);

         if (num_received_messages != 2)
            PUT_ERR("error in comm_recv_callback\n")
      }

      { // test sending of two data packages with different tags

         unsigned send_data[2][4] = {{0,1,2,3}, {3,2,1,0}};

         num_received_messages = 0;

         yac_comm_bsend(send_data[0], 4, COMM_UINT, 0, 0, comm);
         yac_comm_bsend(send_data[1], 4, COMM_UINT, 0, 1, comm);

         yac_comm_recv_callback(4, COMM_UINT, 0, 0, comm, send_data[0],
                                recv_callback, NULL, MSG_PRIO_HIGH);
         yac_comm_recv_callback(4, COMM_UINT, 0, 1, comm, send_data[1],
                                recv_callback, NULL, MSG_PRIO_HIGH);

         yac_comm_wait(comm, 0);
         yac_comm_wait(comm, 1);

         if (num_received_messages != 2)
            PUT_ERR("error in comm_recv_callback\n")
      }

      { // test sending of two data packages with different tags

         unsigned send_data[2][4] = {{0,1,2,3}, {3,2,1,0}};

         num_received_messages = 0;

         yac_comm_bsend(send_data[0], 4, COMM_UINT, 0, 0, comm);
         yac_comm_bsend(send_data[1], 4, COMM_UINT, 0, 1, comm);

         yac_comm_recv_callback(4, COMM_UINT, 0, 1, comm, send_data[1],
                                recv_callback, NULL, MSG_PRIO_HIGH);
         yac_comm_recv_callback(4, COMM_UINT, 0, 0, comm, send_data[0],
                                recv_callback, NULL, MSG_PRIO_HIGH);

         yac_comm_wait(comm, 0);
         yac_comm_wait(comm, 1);

         if (num_received_messages != 2)
            PUT_ERR("error in comm_recv_callback\n")
      }

      { // test sending of two data packages with different tags using blocking recv

         unsigned send_data[2][4] = {{0,1,2,3}, {3,2,1,0}};
         unsigned recv_data[2][4];

         num_received_messages = 0;

         yac_comm_bsend(send_data[0], 4, COMM_UINT, 0, 0, comm);
         yac_comm_bsend(send_data[1], 4, COMM_UINT, 0, 1, comm);

         unsigned recv_count[2] = {4,4};

         yac_comm_recv(recv_data[0], recv_count+0, COMM_UINT, 0, 0, comm);
         yac_comm_recv(recv_data[1], recv_count+1, COMM_UINT, 0, 1, comm);

         if (recv_count[0] != 4 || recv_count[1] != 4)
            PUT_ERR("error in comm_recv count\n")

         unsigned i;

         for (i = 0; i < 4; ++i)
            if (recv_data[0][i] != send_data[0][i] ||
                recv_data[1][i] != send_data[1][i])
               PUT_ERR("error in comm_recv recv_data\n")
      }

      { // test sending of two data packages with different tags using blocking recv

         unsigned send_data[2][4] = {{0,1,2,3}, {3,2,1,0}};
         unsigned recv_data[2][4];

         num_received_messages = 0;

         yac_comm_bsend(send_data[0], 4, COMM_UINT, 0, 0, comm);
         yac_comm_bsend(send_data[1], 4, COMM_UINT, 0, 1, comm);

         unsigned recv_count[2] = {4,4};

         yac_comm_recv(recv_data[1], recv_count+1, COMM_UINT, 0, 1, comm);
         yac_comm_recv(recv_data[0], recv_count+0, COMM_UINT, 0, 0, comm);

         if (recv_count[0] != 4 || recv_count[1] != 4)
            PUT_ERR("error in comm_recv count\n")

         unsigned i;

         for (i = 0; i < 4; ++i)
            if (recv_data[0][i] != send_data[0][i] ||
                recv_data[1][i] != send_data[1][i])
               PUT_ERR("error in comm_recv recv_data\n")
      }

      { // test translation of ranks

         unsigned rank = -1;

         yac_comm_translate_ranks(comm, child_comm, &rank);

         if (rank != 0)
            PUT_ERR("error in comm_translate_ranks\n");
      }

      yac_free_communicator(child_comm);
      yac_free_communicator(comm);
   }

   { // tests with two local rank (two local communicators)
      struct communicator * comm_a, * comm_b;
      struct communicator * child_comm_a, * child_comm_b;

      comm_a = yac_local_comm_new();
      comm_b = yac_local_comm_new();

      child_comm_a = yac_named_local_comm_new(comm_a, "child");
      child_comm_b = yac_named_local_comm_new(comm_b, "child");

      { // tests size of communicator
         if ((yac_get_comm_size(comm_a) != 2) || (yac_get_comm_size(comm_b) != 2))
            PUT_ERR("error in get_comm_size\n")
      }

      { // tests rank returned by the two communicators (one for each virtual process)
         if ((yac_get_comm_rank(comm_a) != 0) || (yac_get_comm_rank(comm_b) != 1))
            PUT_ERR("error in get_comm_rank\n")
      }

      { // test sending of two data packages with different tags

         unsigned send_data[2][4] = {{0,1,2,3}, {3,2,1,0}};

         num_received_messages = 0;

         yac_comm_bsend(send_data[0], 4, COMM_UINT, 0, 0, comm_a);
         yac_comm_bsend(send_data[1], 4, COMM_UINT, 0, 1, comm_a);

         yac_comm_recv_callback(4, COMM_UINT, 0, 1, comm_a, send_data[1],
                                recv_callback, NULL, MSG_PRIO_HIGH);
         yac_comm_recv_callback(4, COMM_UINT, 0, 0, comm_a, send_data[0],
                                recv_callback, NULL, MSG_PRIO_HIGH);

         yac_comm_wait(comm_a, 0);
         yac_comm_wait(comm_a, 1);

         if (num_received_messages != 2)
            PUT_ERR("error in comm_recv_callback\n")

         num_received_messages = 0;
      }

      { // test sending of two data packages with different tags

         unsigned send_data[2][4] = {{0,1,2,3}, {3,2,1,0}};

         num_received_messages = 0;

         yac_comm_bsend(send_data[0], 4, COMM_UINT, 1, 0, comm_b);
         yac_comm_bsend(send_data[1], 4, COMM_UINT, 1, 1, comm_b);

         yac_comm_recv_callback(4, COMM_UINT, 1, 1, comm_b, send_data[1],
                                recv_callback, NULL, MSG_PRIO_HIGH);
         yac_comm_recv_callback(4, COMM_UINT, 1, 0, comm_b, send_data[0],
                                recv_callback, NULL, MSG_PRIO_HIGH);

         yac_comm_wait(comm_b, 0);
         yac_comm_wait(comm_b, 1);

         if (num_received_messages != 2)
            PUT_ERR("error in comm_recv_callback\n")

         num_received_messages = 0;
      }

      { // test sending of two data packages with different tags

         unsigned send_data[2][4] = {{0,1,2,3}, {3,2,1,0}};

         num_received_messages = 0;

         yac_comm_bsend(send_data[0], 4, COMM_UINT, 1, 0, comm_a);
         yac_comm_bsend(send_data[1], 4, COMM_UINT, 1, 1, comm_a);

         yac_comm_recv_callback(4, COMM_UINT, 0, 1, comm_b, send_data[1],
                                recv_callback, NULL, MSG_PRIO_HIGH);
         yac_comm_recv_callback(4, COMM_UINT, 0, 0, comm_b, send_data[0],
                                recv_callback, NULL, MSG_PRIO_HIGH);

         yac_comm_wait(comm_a, 0);
         yac_comm_wait(comm_a, 1);
         yac_comm_wait(comm_b, 0);
         yac_comm_wait(comm_b, 1);

         if (num_received_messages != 2)
            PUT_ERR("error in comm_recv_callback\n")

         num_received_messages = 0;
      }

      { // test sending of two data packages with different tags

         unsigned send_data[2][4] = {{0,1,2,3}, {3,2,1,0}};

         num_received_messages = 0;

         yac_comm_bsend(send_data[0], 4, COMM_UINT, 0, 0, comm_b);
         yac_comm_bsend(send_data[1], 4, COMM_UINT, 0, 1, comm_b);

         yac_comm_recv_callback(4, COMM_UINT, 1, 1, comm_a, send_data[1],
                                recv_callback, NULL, MSG_PRIO_HIGH);
         yac_comm_recv_callback(4, COMM_UINT, 1, 0, comm_a, send_data[0],
                                recv_callback, NULL, MSG_PRIO_HIGH);

         yac_comm_wait(comm_a, 0);
         yac_comm_wait(comm_a, 1);
         yac_comm_wait(comm_b, 0);
         yac_comm_wait(comm_b, 1);

         if (num_received_messages != 2)
            PUT_ERR("error in comm_recv_callback\n")

         num_received_messages = 0;
      }

      { // test exchange of two data packages with different tags between processes

         unsigned send_data[2][4] = {{0,1,2,3}, {3,2,1,0}};

         num_received_messages = 0;

         yac_comm_recv_callback(4, COMM_UINT, 1, 1, comm_a, send_data[0],
                                recv_callback, NULL, MSG_PRIO_HIGH);
         yac_comm_recv_callback(4, COMM_UINT, 0, 2, comm_b, send_data[0],
                                recv_callback, NULL, MSG_PRIO_HIGH);
         yac_comm_recv_callback(4, COMM_UINT, 1, 3, comm_a, send_data[1],
                                recv_callback, NULL, MSG_PRIO_HIGH);
         yac_comm_recv_callback(4, COMM_UINT, 0, 4, comm_b, send_data[1],
                                recv_callback, NULL, MSG_PRIO_HIGH);

         yac_comm_bsend(send_data[0], 4, COMM_UINT, 1, 2, comm_a);
         yac_comm_bsend(send_data[1], 4, COMM_UINT, 1, 4, comm_a);
         yac_comm_bsend(send_data[0], 4, COMM_UINT, 0, 1, comm_b);
         yac_comm_bsend(send_data[1], 4, COMM_UINT, 0, 3, comm_b);

         yac_comm_wait(comm_a, 1), yac_comm_wait(comm_b, 1);
         yac_comm_wait(comm_a, 2), yac_comm_wait(comm_b, 2);
         yac_comm_wait(comm_a, 3), yac_comm_wait(comm_b, 3);
         yac_comm_wait(comm_a, 4), yac_comm_wait(comm_b, 4);

         if (num_received_messages != 4)
            PUT_ERR("error in comm_recv_callback\n")

         num_received_messages = 0;
      }

      { // test packing and unpacking

         double   send_data_dble[2][2] = {{0,1},{2,3}};
         int      send_data_int [2][2] = {{4,5},{6,7}};
         unsigned send_data_uint[2][2] = {{8,9},{10,11}};

         if (yac_comm_pack_size(2, COMM_DBLE, comm_a) != 2 * sizeof(double))
            PUT_ERR("error in comm_pack_size\n");

         if (yac_comm_pack_size(2, COMM_INT,  comm_a) != 2 * sizeof(int))
            PUT_ERR("error in comm_pack_size\n");

         if (yac_comm_pack_size(2, COMM_UINT, comm_a) != 2 * sizeof(unsigned))
            PUT_ERR("error in comm_pack_size\n");

         char send_buffer[2][2*sizeof(double)+2*sizeof(int)+2*sizeof(unsigned)];
         struct communicator * comm[2] = {comm_a, comm_b};

         for (int i = 0; i < 2; ++i) {

            int position = 0;

            yac_comm_pack(send_data_dble[i], 2, COMM_DBLE, send_buffer[i],
                          2*sizeof(double)+2*sizeof(int)+2*sizeof(unsigned),
                          &position, comm[i]);
            yac_comm_pack(send_data_int[i], 2, COMM_INT, send_buffer[i],
                          2*sizeof(double)+2*sizeof(int)+2*sizeof(unsigned),
                          &position, comm[i]);
            yac_comm_pack(send_data_uint[i], 2, COMM_UINT, send_buffer[i],
                          2*sizeof(double)+2*sizeof(int)+2*sizeof(unsigned),
                          &position, comm[i]);
         }

         unsigned count = 2*sizeof(double)+2*sizeof(int)+2*sizeof(unsigned);

         for (int i = 0; i < 2; ++i)
            yac_comm_bsend(send_buffer[i], count, COMM_PACKED, i^1, 0, comm[i]);

         char recv_buffer[2][count];

         for (int i = 0; i < 2; ++i)
            yac_comm_recv(recv_buffer[i], &count, COMM_PACKED, i^1, 0, comm[i]);

         double   recv_data_dble[2];
         int      recv_data_int [2];
         unsigned recv_data_uint[2];

         for (int i = 0; i < 2; ++i) {

            int position = 0;

            yac_comm_unpack(recv_buffer[i], count, &position, recv_data_dble, 2, COMM_DBLE,
                            comm[i]);
            yac_comm_unpack(recv_buffer[i], count, &position, recv_data_int, 2, COMM_INT,
                            comm[i]);
            yac_comm_unpack(recv_buffer[i], count, &position, recv_data_uint, 2, COMM_UINT,
                            comm[i]);

            for (int j = 0; j < 2; ++j) {

               if (recv_data_dble[j] != send_data_dble[i^1][j])
                  PUT_ERR("error in packing/unpacking (dble)\n");
               if (recv_data_int[j] != send_data_int[i^1][j])
                  PUT_ERR("error in packing/unpacking (int)\n");
               if (recv_data_uint[j] != send_data_uint[i^1][j])
                  PUT_ERR("error in packing/unpacking (uint)\n");
            }
         }
      }

      { // test translation of ranks

         unsigned rank[2][2] = {{-1,-1},{-1,-1}};

         yac_comm_translate_ranks(comm_a, child_comm_a, rank[0]);
         yac_comm_translate_ranks(comm_b, child_comm_b, rank[1]);

         for (int i = 0; i < 4; ++i)
            if (rank[i&1][i>>1] != i>>1)
               PUT_ERR("error in comm_translate_ranks\n");
      }

      yac_free_communicator(child_comm_a);
      yac_free_communicator(child_comm_b);
      yac_free_communicator(comm_a);
      yac_free_communicator(comm_b);
   }

   { // tests with a single local rank
      struct communicator * comm;

      comm = yac_local_comm_new();

      { // test the cancelation of asynchronous receives

         unsigned send_data[2][4] = {{0,1,2,3}, {3,2,1,0}};

         yac_comm_recv_callback(4, COMM_UINT, 0, 1, comm, send_data[0],
                                recv_callback, recv_callback_cancel,
                                MSG_PRIO_HIGH);
         yac_comm_recv_callback(4, COMM_UINT, 0, 2, comm, send_data[0],
                                recv_callback, recv_callback_cancel,
                                MSG_PRIO_HIGH);
         yac_comm_recv_callback(4, COMM_UINT, 0, 3, comm, send_data[1],
                                recv_callback, recv_callback_cancel,
                                MSG_PRIO_HIGH);
         yac_comm_recv_callback(4, COMM_UINT, 0, 4, comm, send_data[1],
                                recv_callback, recv_callback_cancel,
                                MSG_PRIO_HIGH);

         yac_comm_cancel_recv(comm, 1);
         yac_comm_bsend(send_data[0], 4, COMM_UINT, 0, 2, comm);

         if (num_received_messages != 1)
            PUT_ERR("error in comm_recv_callback\n")
         if (num_canceled_messages != 1)
            PUT_ERR("error in comm_recv_callback\n")

         num_received_messages = 0;
         num_canceled_messages = 0;

         yac_comm_bsend(send_data[1], 4, COMM_UINT, 0, 3, comm);
         yac_comm_cancel_recv(comm, 4);

         if (num_received_messages != 1)
            PUT_ERR("error in comm_recv_callback\n")
         if (num_canceled_messages != 1)
            PUT_ERR("error in comm_recv_callback\n")

         num_received_messages = 0;
         num_canceled_messages = 0;
      }
      
      yac_free_communicator(comm);
   }

   yac_comm_finalize();

   return TEST_EXIT_CODE;
}

void recv_callback(struct communicator * comm, struct comm_message message,
                   void * orig_data) {

   if (message.count != 4)
      PUT_ERR("error in message.count\n")

   if (message.dst_rank != yac_get_comm_rank(comm))
      PUT_ERR("error in message.dst_rank\n")

   unsigned * send_data = orig_data;
   unsigned i;

   for (i = 0; i < 4; ++i)
      if (((unsigned *)(message.buffer))[i] != send_data[i])
         PUT_ERR("error in message.buffer\n")

   num_received_messages++;
}

void recv_callback_cancel(struct communicator * comm, void * orig_data) {

   num_canceled_messages++;
}
