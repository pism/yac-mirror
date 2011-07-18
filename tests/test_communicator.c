#include <stdlib.h>
#include <stdio.h>

#include "communicator.h"
#include "communicator_local.h"

unsigned num_errors = 0;
unsigned num_received_messages = 0;
unsigned num_canceled_messages = 0;

void recv_callback(struct communicator * comm, struct comm_message message,
                   void * orig_data) {

   if (message.count != 4)
      fputs("error in message.count\n",stderr), num_errors++;

   if (message.dst_rank != get_comm_rank(*comm))
      fputs("error in message.dst_rank\n",stderr), num_errors++;

   unsigned * send_data = orig_data;
   unsigned i;

   for (i = 0; i < 4; ++i)
      if (((unsigned *)(message.buffer))[i] != send_data[i])
         fputs("error in message.buffer\n",stderr), num_errors++;

   num_received_messages++;
}

void recv_callback_cancel(struct communicator * comm, void * orig_data) {

   num_canceled_messages++;
}

int main (void) {

   { // tests with a single local rank
      struct communicator comm;

      init_local_comm(&comm);

      {
         if (get_comm_size(comm) != 1)
            fputs("error in get_comm_size\n",stderr), num_errors++;
      }

      {
         unsigned ids[3];

         ids[0] = get_unique_comm_tag(comm, "corner");
         ids[1] = get_unique_comm_tag(comm, "cell");
         ids[2] = get_unique_comm_tag(comm, "edge");

         if (ids[0] == ids[1] || ids[0] == ids[2] || ids[1] == ids[2])
            fputs("error in get_unique_comm_tag\n",stderr), num_errors++;
      }

      { // test sending of data (first send then recv)

         unsigned send_data[4] = {0,1,2,3};

         num_received_messages = 0;

         comm_bsend(send_data, 4, COMM_UINT, 0, 0, &comm);

         comm_recv_callback(4, COMM_UINT, 0, 0, &comm, send_data,
                            recv_callback, NULL);

         comm_wait(&comm, 0);

         if (num_received_messages != 1)
            fputs("error in comm_recv_callback\n",stderr), num_errors++;
      }

      { // test sending of data (first recv then send)

         unsigned send_data[4] = {0,1,2,3};

         num_received_messages = 0;

         comm_recv_callback(4, COMM_UINT, 0, 0, &comm, send_data,
                            recv_callback, NULL);

         comm_bsend(send_data, 4, COMM_UINT, 0, 0, &comm);

         comm_wait(&comm, 0);

         if (num_received_messages != 1)
            fputs("error in comm_recv_callback\n",stderr), num_errors++;
      }

      { // test sending of two data packages (first send then recv)

         unsigned send_data[2][4] = {{0,1,2,3}, {3,2,1,0}};

         num_received_messages = 0;

         comm_bsend(send_data[0], 4, COMM_UINT, 0, 0, &comm);
         comm_bsend(send_data[1], 4, COMM_UINT, 0, 0, &comm);

         comm_recv_callback(4, COMM_UINT, 0, 0, &comm, send_data[0],
                            recv_callback, NULL);
         comm_recv_callback(4, COMM_UINT, 0, 0, &comm, send_data[1],
                            recv_callback, NULL);

         comm_wait(&comm, 0);

         if (num_received_messages != 2)
            fputs("error in comm_recv_callback\n",stderr), num_errors++;
      }

      { // test sending of two data packages (first recv then send)

         unsigned send_data[2][4] = {{0,1,2,3}, {3,2,1,0}};

         num_received_messages = 0;

         comm_recv_callback(4, COMM_UINT, 0, 0, &comm, send_data[0],
                            recv_callback, NULL);
         comm_recv_callback(4, COMM_UINT, 0, 0, &comm, send_data[1],
                            recv_callback, NULL);

         comm_bsend(send_data[0], 4, COMM_UINT, 0, 0, &comm);
         comm_bsend(send_data[1], 4, COMM_UINT, 0, 0, &comm);

         comm_wait(&comm, 0);

         if (num_received_messages != 2)
            fputs("error in comm_recv_callback\n",stderr), num_errors++;
      }

      { // test sending of two data packages with different tags

         unsigned send_data[2][4] = {{0,1,2,3}, {3,2,1,0}};

         num_received_messages = 0;

         comm_bsend(send_data[0], 4, COMM_UINT, 0, 0, &comm);
         comm_bsend(send_data[1], 4, COMM_UINT, 0, 1, &comm);

         comm_recv_callback(4, COMM_UINT, 0, 0, &comm, send_data[0],
                            recv_callback, NULL);
         comm_recv_callback(4, COMM_UINT, 0, 1, &comm, send_data[1],
                            recv_callback, NULL);

         comm_wait(&comm, 0);
         comm_wait(&comm, 1);

         if (num_received_messages != 2)
            fputs("error in comm_recv_callback\n",stderr), num_errors++;
      }

      { // test sending of two data packages with different tags

         unsigned send_data[2][4] = {{0,1,2,3}, {3,2,1,0}};

         num_received_messages = 0;

         comm_bsend(send_data[0], 4, COMM_UINT, 0, 0, &comm);
         comm_bsend(send_data[1], 4, COMM_UINT, 0, 1, &comm);

         comm_recv_callback(4, COMM_UINT, 0, 1, &comm, send_data[1],
                            recv_callback, NULL);
         comm_recv_callback(4, COMM_UINT, 0, 0, &comm, send_data[0],
                            recv_callback, NULL);

         comm_wait(&comm, 0);
         comm_wait(&comm, 1);

         if (num_received_messages != 2)
            fputs("error in comm_recv_callback\n",stderr), num_errors++;
      }

      { // test sending of two data packages with different tags using blocking recv

         unsigned send_data[2][4] = {{0,1,2,3}, {3,2,1,0}};
         unsigned recv_data[2][4];

         num_received_messages = 0;

         comm_bsend(send_data[0], 4, COMM_UINT, 0, 0, &comm);
         comm_bsend(send_data[1], 4, COMM_UINT, 0, 1, &comm);

         unsigned recv_count[2] = {4,4};

         comm_recv(recv_data[0], recv_count+0, COMM_UINT, 0, 0, &comm);
         comm_recv(recv_data[1], recv_count+1, COMM_UINT, 0, 1, &comm);

         if (recv_count[0] != 4 || recv_count[1] != 4)
            fputs("error in comm_recv count\n",stderr), num_errors++;

         unsigned i;

         for (i = 0; i < 4; ++i)
            if (recv_data[0][i] != send_data[0][i] ||
                recv_data[1][i] != send_data[1][i])
               fputs("error in comm_recv recv_data\n",stderr), num_errors++;
      }

      { // test sending of two data packages with different tags using blocking recv

         unsigned send_data[2][4] = {{0,1,2,3}, {3,2,1,0}};
         unsigned recv_data[2][4];

         num_received_messages = 0;

         comm_bsend(send_data[0], 4, COMM_UINT, 0, 0, &comm);
         comm_bsend(send_data[1], 4, COMM_UINT, 0, 1, &comm);

         unsigned recv_count[2] = {4,4};

         comm_recv(recv_data[1], recv_count+1, COMM_UINT, 0, 1, &comm);
         comm_recv(recv_data[0], recv_count+0, COMM_UINT, 0, 0, &comm);

         if (recv_count[0] != 4 || recv_count[1] != 4)
            fputs("error in comm_recv count\n",stderr), num_errors++;

         unsigned i;

         for (i = 0; i < 4; ++i)
            if (recv_data[0][i] != send_data[0][i] ||
                recv_data[1][i] != send_data[1][i])
               fputs("error in comm_recv recv_data\n",stderr), num_errors++;
      }

      free_communicator(&comm);
   }

   { // tests with two local rank (two local communicators)
      struct communicator comm_a, comm_b;

      init_local_comm(&comm_a);
      init_local_comm(&comm_b);

      {
         if ((get_comm_size(comm_a) != 2) || (get_comm_size(comm_b) != 2))
            fputs("error in get_comm_size\n",stderr), num_errors++;
      }

      {
         if ((get_comm_rank(comm_a) != 0) || (get_comm_rank(comm_b) != 1))
            fputs("error in get_comm_rank\n",stderr), num_errors++;
      }

      { // test sending of two data packages with different tags

         unsigned send_data[2][4] = {{0,1,2,3}, {3,2,1,0}};

         num_received_messages = 0;

         comm_bsend(send_data[0], 4, COMM_UINT, 0, 0, &comm_a);
         comm_bsend(send_data[1], 4, COMM_UINT, 0, 1, &comm_a);

         comm_recv_callback(4, COMM_UINT, 0, 1, &comm_a, send_data[1],
                            recv_callback, NULL);
         comm_recv_callback(4, COMM_UINT, 0, 0, &comm_a, send_data[0],
                            recv_callback, NULL);

         comm_wait(&comm_a, 0);
         comm_wait(&comm_a, 1);

         if (num_received_messages != 2)
            fputs("error in comm_recv_callback\n",stderr), num_errors++;

         num_received_messages = 0;
      }

      { // test sending of two data packages with different tags

         unsigned send_data[2][4] = {{0,1,2,3}, {3,2,1,0}};

         num_received_messages = 0;

         comm_bsend(send_data[0], 4, COMM_UINT, 1, 0, &comm_b);
         comm_bsend(send_data[1], 4, COMM_UINT, 1, 1, &comm_b);

         comm_recv_callback(4, COMM_UINT, 1, 1, &comm_b, send_data[1],
                            recv_callback, NULL);
         comm_recv_callback(4, COMM_UINT, 1, 0, &comm_b, send_data[0],
                            recv_callback, NULL);

         comm_wait(&comm_b, 0);
         comm_wait(&comm_b, 1);

         if (num_received_messages != 2)
            fputs("error in comm_recv_callback\n",stderr), num_errors++;

         num_received_messages = 0;
      }

      { // test sending of two data packages with different tags

         unsigned send_data[2][4] = {{0,1,2,3}, {3,2,1,0}};

         num_received_messages = 0;

         comm_bsend(send_data[0], 4, COMM_UINT, 1, 0, &comm_a);
         comm_bsend(send_data[1], 4, COMM_UINT, 1, 1, &comm_a);

         comm_recv_callback(4, COMM_UINT, 0, 1, &comm_b, send_data[1],
                            recv_callback, NULL);
         comm_recv_callback(4, COMM_UINT, 0, 0, &comm_b, send_data[0],
                            recv_callback, NULL);

         comm_wait(&comm_a, 0);
         comm_wait(&comm_a, 1);
         comm_wait(&comm_b, 0);
         comm_wait(&comm_b, 1);

         if (num_received_messages != 2)
            fputs("error in comm_recv_callback\n",stderr), num_errors++;

         num_received_messages = 0;
      }

      { // test sending of two data packages with different tags

         unsigned send_data[2][4] = {{0,1,2,3}, {3,2,1,0}};

         num_received_messages = 0;

         comm_bsend(send_data[0], 4, COMM_UINT, 0, 0, &comm_b);
         comm_bsend(send_data[1], 4, COMM_UINT, 0, 1, &comm_b);

         comm_recv_callback(4, COMM_UINT, 1, 1, &comm_a, send_data[1],
                            recv_callback, NULL);
         comm_recv_callback(4, COMM_UINT, 1, 0, &comm_a, send_data[0],
                            recv_callback, NULL);

         comm_wait(&comm_a, 0);
         comm_wait(&comm_a, 1);
         comm_wait(&comm_b, 0);
         comm_wait(&comm_b, 1);

         if (num_received_messages != 2)
            fputs("error in comm_recv_callback\n",stderr), num_errors++;

         num_received_messages = 0;
      }

      { // test exchange of two data packages with different tags between processes

         unsigned send_data[2][4] = {{0,1,2,3}, {3,2,1,0}};

         num_received_messages = 0;

         comm_recv_callback(4, COMM_UINT, 1, 1, &comm_a, send_data[0],
                            recv_callback, NULL);
         comm_recv_callback(4, COMM_UINT, 0, 2, &comm_b, send_data[0],
                            recv_callback, NULL);
         comm_recv_callback(4, COMM_UINT, 1, 3, &comm_a, send_data[1],
                            recv_callback, NULL);
         comm_recv_callback(4, COMM_UINT, 0, 4, &comm_b, send_data[1],
                            recv_callback, NULL);

         comm_bsend(send_data[0], 4, COMM_UINT, 1, 2, &comm_a);
         comm_bsend(send_data[1], 4, COMM_UINT, 1, 4, &comm_a);
         comm_bsend(send_data[0], 4, COMM_UINT, 0, 1, &comm_b);
         comm_bsend(send_data[1], 4, COMM_UINT, 0, 3, &comm_b);

         comm_wait(&comm_a, 1), comm_wait(&comm_b, 1);
         comm_wait(&comm_a, 2), comm_wait(&comm_b, 2);
         comm_wait(&comm_a, 3), comm_wait(&comm_b, 3);
         comm_wait(&comm_a, 4), comm_wait(&comm_b, 4);

         if (num_received_messages != 4)
            fputs("error in comm_recv_callback\n",stderr), num_errors++;

         num_received_messages = 0;
      }

      free_communicator(&comm_a);
      free_communicator(&comm_b);
   }

   {

      struct communicator comm;

      init_local_comm(&comm);

      { // test the cancelation of asynchronous receives

         unsigned send_data[2][4] = {{0,1,2,3}, {3,2,1,0}};

         comm_recv_callback(4, COMM_UINT, 0, 1, &comm, send_data[0],
                            recv_callback, recv_callback_cancel);
         comm_recv_callback(4, COMM_UINT, 0, 2, &comm, send_data[0],
                            recv_callback, recv_callback_cancel);
         comm_recv_callback(4, COMM_UINT, 0, 3, &comm, send_data[1],
                            recv_callback, recv_callback_cancel);
         comm_recv_callback(4, COMM_UINT, 0, 4, &comm, send_data[1],
                            recv_callback, recv_callback_cancel);

         comm_cancel_recv(&comm, 1);
         comm_bsend(send_data[0], 4, COMM_UINT, 0, 2, &comm);

         if (num_received_messages != 1)
            fputs("error in comm_recv_callback\n",stderr), num_errors++;
         if (num_canceled_messages != 1)
            fputs("error in comm_recv_callback\n",stderr), num_errors++;

         num_received_messages = 0;
         num_canceled_messages = 0;

         comm_bsend(send_data[1], 4, COMM_UINT, 0, 3, &comm);
         comm_cancel_recv(&comm, 4);

         if (num_received_messages != 1)
            fputs("error in comm_recv_callback\n",stderr), num_errors++;
         if (num_canceled_messages != 1)
            fputs("error in comm_recv_callback\n",stderr), num_errors++;

         num_received_messages = 0;
         num_canceled_messages = 0;
      }
      
      free_communicator(&comm);
   }

   return (num_errors == 0)?EXIT_SUCCESS:EXIT_FAILURE;
}