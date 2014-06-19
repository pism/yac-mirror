/**
 * @file test_data_exchange.c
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

#include "tests.h"
#include "communicator.h"
#include "communicator_local.h"
#include "domain.h"
#include "points.h"
#include "data_exchange.h"

int main(void) {

   { // exchange between 3 processes

      //---------------
      // setup
      //---------------

      unsigned i, j, k, l;

      // comm worlds on all processes
      struct communicator * comm[3];

      for (i = 0; i < 3; ++i)
         comm[i] = local_comm_new();

      char * name = "dummy";

      // exchange data structure on each process
      struct data_exchange exchange[3];

      for (i = 0; i < 3; ++i)
         init_data_exchange(exchange+i, comm[i], name, name, NULL, NULL, NULL);

      // local data of each process (each process has two domains)
      // ([process rank][domain idx][points idx])
      // the global data array (size 9) is distributed among the 3 processes
      // global data array:         0, 1, 2, 3, 4, 5, 6, 7, 8
      // subdomain 0 on process 0 has: 0, 1, 2, 3
      // subdomain 0 on process 1 has:          3, 4, 5, 6
      // subdomain 0 on process 2 has: 0,                6, 7, 8
      // subdomain 1 on process 0 has: 0,                6, 7, 8
      // subdomain 1 on process 1 has:          3, 4, 5, 6
      // subdomain 1 on process 2 has: 0, 1, 2, 3
      double local_data[3][2][9] = {{{ 0, 1, 2, 3,-1,-1,-1,-1,-1},
                                     { 0,-1,-1,-1,-1,-1, 6, 7, 8}},
                                    {{-1,-1,-1, 3, 4, 5, 6,-1,-1},
                                     {-1,-1,-1, 3, 4, 5, 6,-1,-1}},
                                    {{ 0,-1,-1,-1,-1,-1, 6, 7, 8},
                                     { 0, 1, 2, 3,-1,-1,-1,-1,-1}}};

      // exchange data
      // the exchange data defined here tries to exchange data between subdomains 0 of
      // each process and between subdomains 1 of each process so that each subdomain has
      // the full data after the exchange
      unsigned num_subdomains;

      num_subdomains = 2;

      unsigned buffer_position[5] = {0,1,2,3,4};

      // [local rank][remote rank][subdomain idx]
      // e.g. process 0 sends to 0: nothing
      //                sends to 1: 3 points from subdomain 0 and 2 points from subdomain 1
      //                sends to 2: 2 points from subdomain 0 and 3 points from subdomain 1
      unsigned num_send_points_per_rank_per_subdomain[3][3][2] = {{{0,0},{3,2},{2,3}},
                                                                  {{2,3},{0,0},{3,2}},
                                                                  {{3,2},{2,3},{0,0}}};
      // [local rank][remote rank][point idx]
      // e.g. process 0 sends to 0: nothing
      //                sends to 1: from subdomain 0 points at position 0,1,2 and
      //                            from subdomain 1 points at position 7,8
      //                sends to 2: from subdomain 0 points at position 1,2 and
      //                            from subdomain 1 points at position 6,7,8
      unsigned send_indices[3][3][5] = {{{0,0,0,0,0},{0,1,2,7,8},{1,2,6,7,8}},
                                        {{4,5,3,4,5},{0,0,0,0,0},{3,4,5,4,5}},
                                        {{6,7,8,1,2},{7,8,0,1,2},{0,0,0,0,0}}};

      // [local rank][remote rank][subdomain idx]
      // e.g. process 0 receives from 0: nothing
      //                receives from 1: 2 points for subdomain 0 and 3 points for subdomain 1
      //                receives from 2: 3 points for subdomain 0 and 2 points for subdomain 1
      unsigned num_recv_points_per_rank_per_subdomain[3][3][2] = {{{0,0},{2,3},{3,2}},
                                                                  {{3,2},{0,0},{2,3}},
                                                                  {{2,3},{3,2},{0,0}}};
      // [local rank][remote rank][points idx]
      // e.g. process 0 receives from 0: nothing
      //                receives from 1: for subdomain 0 points at position 5,4 and
      //                                 for subdomain 1 points at position 3,4,5
      //                receives from 2: for subdomain 0 points at position 6,7 and
      //                                 for subdomain 1 points at position 1,2
      unsigned recv_indices[3][3][5] = {{{0,0,0,0,0},{4,5,3,4,5},{6,7,8,1,2}},
                                        {{0,1,2,7,8},{0,0,0,0,0},{7,8,0,1,2}},
                                        {{1,2,6,7,8},{3,4,5,4,5},{0,0,0,0,0}}};

      // for all processes
      for (i = 0; i < 3; ++i) {
         // for all ranks
         for (j = 0; j < 3; ++j) {

            if (i == j) continue;

            set_dependencies(&(exchange[i].data[j].send_points_per_subdomain), num_subdomains,
                             num_send_points_per_rank_per_subdomain[i][j], send_indices[i][j]);
            exchange[i].data[j].send_buffer_position = buffer_position;
            set_dependencies(&(exchange[i].data[j].recv_points_per_subdomain), num_subdomains,
                             num_recv_points_per_rank_per_subdomain[i][j], recv_indices[i][j]);
            exchange[i].data[j].recv_buffer_position = buffer_position;
         }
      }

      //---------------
      // testing
      //---------------

      { // test normal exchange ("-1" are dummy values that should be overwritten by the exchange)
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

      { // test bundled data exchange (2 fields per collection) ("-1" are dummy values)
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

         double ** collection_send_data[3][2];
         double ** collection_recv_data[3][2];

         for (i = 0; i < 3; ++i) // processes
            for (j = 0; j < 2; ++j) { // fields
               collection_send_data[i][j] = domain_send_data[i][j];
               collection_recv_data[i][j] = domain_recv_data[i][j];
            }

         for (i = 0; i < 3; ++i)
            exchange_data_collection_get_async(exchange[i], 2, collection_recv_data[i]);

         for (i = 0; i < 3; ++i)
            exchange_data_collection_put(exchange[i], 2, collection_send_data[i]);

         for (i = 0; i < 3; ++i)
            exchange_data_sync(exchange[i]);

         for (i = 0; i < 3; ++i) // process
            for (j = 0; j < 2; ++j) // field
               for (k = 0; k < 2; ++k) // subdomain
                  for (l = 0; l < 9; ++l) // element
                     if (collection_recv_data[i][j][k][l] != l + j * 10)
                        PUT_ERR("error in data exchange\n");
      }

      //---------------
      // cleanup
      //---------------

      // freeing does not work properly because the data for send_points_per_subdomain and
      // recv_points_per_subdomain are on the stack
      //for (i = 0; i < 3; ++i)
         //free_data_exchange(exchange+i);

      for (i = 0; i < 3; ++i)
         free_communicator(comm[i]);
   }

   return TEST_EXIT_CODE;
}
