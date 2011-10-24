#include "tests.h"
#include "communicator.h"
#include "communicator_local.h"
#include "domain.h"
#include "points.h"
#include "data_exchange.h"

int main(void) {

   { // exchange between 3 processes

      unsigned i, j, k, l;

      // comm worlds on all processes
      struct communicator comm[3];

      for (i = 0; i < 3; ++i)
         init_local_comm(comm+i);

      char * name = "dummy";

      // exchange data structure on each process
      struct data_exchange exchange[3];

      for (i = 0; i < 3; ++i)
         init_data_exchange(exchange+i, comm+i, name, name, NULL, NULL, NULL);

      // local data of each process (each process has two domains)
      double local_data[3][2][9] = {{{ 0, 1, 2, 3,-1,-1,-1,-1,-1},
                                     { 0,-1,-1,-1,-1,-1, 6, 7, 8}},
                                    {{-1,-1,-1, 3, 4, 5, 6,-1,-1},
                                     {-1,-1,-1, 3, 4, 5, 6,-1,-1}},
                                    {{ 0,-1,-1,-1,-1,-1, 6, 7, 8},
                                     { 0, 1, 2, 3,-1,-1,-1,-1,-1}}};

      // exchange data
      unsigned num_subdomains;

      num_subdomains = 2;

      unsigned buffer_position[5] = {0,1,2,3,4};

      unsigned num_recv_points_per_ranck_per_subdomain[3][3][2] = {{{0,0},{3,2},{2,3}},
                                                                  {{2,3},{0,0},{3,2}},
                                                                  {{3,2},{2,3},{0,0}}};
      unsigned send_indices[3][3][5] = {{{0,0,0,0,0},{0,1,2,7,8},{1,2,6,7,8}},
                                        {{4,5,3,4,5},{0,0,0,0,0},{3,4,5,4,5}},
                                        {{6,7,8,1,2},{7,8,0,1,2},{0,0,0,0,0}}};
      unsigned num_send_points_per_rank_per_subdomain[3][3][2] = {{{0,0},{2,3},{3,2}},
                                                                  {{3,2},{0,0},{2,3}},
                                                                  {{2,3},{3,2},{0,0}}};
      unsigned recv_indices[3][3][5] = {{{0,0,0,0,0},{4,5,3,4,5},{6,7,8,1,2}},
                                        {{0,1,2,7,8},{0,0,0,0,0},{7,8,0,1,2}},
                                        {{1,2,6,7,8},{3,4,5,4,5},{0,0,0,0,0}}};

      // for all processes
      for (i = 0; i < 3; ++i) {
         // for all ranks
         for (j = 0; j < 3; ++j) {

            if (i == j) continue;

            set_dependencies(&(exchange[i].data[j].send_points_per_subdomain), num_subdomains,
                             num_recv_points_per_ranck_per_subdomain[i][j], send_indices[i][j]);
            exchange[i].data[j].send_buffer_position = buffer_position;
            set_dependencies(&(exchange[i].data[j].recv_points_per_subdomain), num_subdomains,
                             num_send_points_per_rank_per_subdomain[i][j], recv_indices[i][j]);
            exchange[i].data[j].recv_buffer_position = buffer_position;
         }
      }

      { // test normal exchange
         double recv_data[3][2][9] = {{{ 0, 1, 2, 3,-1,-1,-1,-1,-1},
                                       { 0,-1,-1,-1,-1,-1, 6, 7, 8}},
                                      {{-1,-1,-1, 3, 4, 5, 6,-1,-1},
                                       {-1,-1,-1, 3, 4, 5, 6,-1,-1}},
                                      {{ 0,-1,-1,-1,-1,-1, 6, 7, 8},
                                       { 0, 1, 2, 3,-1,-1,-1,-1,-1}}};
         double * p_send_data[3][2];
         double * p_recv_data[3][2];

         for (i = 0; i < 3; ++i)
            for (j = 0; j < 2; ++j)
               p_recv_data[i][j] = recv_data[i][j], p_send_data[i][j] = local_data[i][j];

         for (i = 0; i < 3; ++i)
            exchange_data_get_async(exchange[i], p_recv_data[i]);

         for (i = 0; i < 3; ++i)
            exchange_data_put(exchange[i], p_send_data[i]);

         for (i = 0; i < 3; ++i)
            exchange_data_sync(exchange[i]);

         for (i = 0; i < 3; ++i)
            for (j = 0; j < 2; ++j)
               for (k = 0; k < 9; ++k)
                  if (recv_data[i][j][k] != k)
                     PUT_ERR("error in data exchange\n");
      }

      { // test bundled data exchange ( 2 fileds per bundle)
         double send_data[3][2][2][9] = {{{{ 0, 1, 2, 3,-1,-1,-1,-1,-1},
                                           { 0,-1,-1,-1,-1,-1, 6, 7, 8}},
                                          {{10,11,12,13,-1,-1,-1,-1,-1},
                                           {10,-1,-1,-1,-1,-1,16,17,18}}},
                                         {{{-1,-1,-1, 3, 4, 5, 6,-1,-1},
                                           {-1,-1,-1, 3, 4, 5, 6,-1,-1}},
                                          {{-1,-1,-1,13,14,15,16,-1,-1},
                                           {-1,-1,-1,13,14,15,16,-1,-1}}},
                                         {{{ 0,-1,-1,-1,-1,-1, 6, 7, 8},
                                           { 0, 1, 2, 3,-1,-1,-1,-1,-1}},
                                          {{10,-1,-1,-1,-1,-1,16,17,18},
                                           {10,11,12,13,-1,-1,-1,-1,-1}}}};
         double recv_data[3][2][2][9] = {{{{ 0, 1, 2, 3,-1,-1,-1,-1,-1},
                                           { 0,-1,-1,-1,-1,-1, 6, 7, 8}},
                                          {{10,11,12,13,-1,-1,-1,-1,-1},
                                           {10,-1,-1,-1,-1,-1,16,17,18}}},
                                         {{{-1,-1,-1, 3, 4, 5, 6,-1,-1},
                                           {-1,-1,-1, 3, 4, 5, 6,-1,-1}},
                                          {{-1,-1,-1,13,14,15,16,-1,-1},
                                           {-1,-1,-1,13,14,15,16,-1,-1}}},
                                         {{{ 0,-1,-1,-1,-1,-1, 6, 7, 8},
                                           { 0, 1, 2, 3,-1,-1,-1,-1,-1}},
                                          {{10,-1,-1,-1,-1,-1,16,17,18},
                                           {10,11,12,13,-1,-1,-1,-1,-1}}}};

         double * domain_send_data[3][2][2];
         double * domain_recv_data[3][2][2];

         for (i = 0; i < 3; ++i) // processes
            for (j = 0; j < 2; ++j) // fields
               for (k = 0; k < 2; ++k) { // subdomains
                  domain_send_data[i][j][k] = recv_data[i][j][k];
                  domain_recv_data[i][j][k] = send_data[i][j][k];
               }

         double ** bundle_send_data[3][2];
         double ** bundle_recv_data[3][2];

         for (i = 0; i < 3; ++i) // processes
            for (j = 0; j < 2; ++j) { // fields
               bundle_send_data[i][j] = domain_send_data[i][j];
               bundle_recv_data[i][j] = domain_recv_data[i][j];
            }

         for (i = 0; i < 3; ++i)
            exchange_data_bundle_get_async(exchange[i], 2, bundle_recv_data[i]);

         for (i = 0; i < 3; ++i)
            exchange_data_bundle_put(exchange[i], 2, bundle_send_data[i]);

         for (i = 0; i < 3; ++i)
            exchange_data_sync(exchange[i]);

         for (i = 0; i < 3; ++i) // process
            for (j = 0; j < 2; ++j) // field
               for (k = 0; k < 2; ++k) // subdomain
                  for (l = 0; l < 9; ++l) // element
                     if (bundle_recv_data[i][j][k][l] != l + j * 10)
                        PUT_ERR("error in data exchange\n");
      }

      // freeing does not work properly because the data for send_points_per_subdomain and
      // recv_points_per_subdomain are on the stack
      //for (i = 0; i < 3; ++i)
         //free_data_exchange(exchange+i);

      for (i = 0; i < 3; ++i)
         free_communicator(comm+i);
   }

   return TEST_EXIT_CODE;
}
