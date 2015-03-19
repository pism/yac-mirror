// #define VERBOSE
/**
 * @file test_load_balancer.c
 *
 * @copyright Copyright  (C)  2015 DKRZ, MPI-M
 *
 * @version 1.0
 *
 * @author Moritz Hanke <hanke@dkrz.de>
 *
 */
/*
 * Keywords:
 *
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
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
#include <string.h>

#define VERBOSE

#include "tests.h"

#include "load_balancer.h"
#include "communicator.h"
#include "communicator_local.h"

static void process_data_package(void * in_data, unsigned in_data_size,
                                 void * result, unsigned result_size,
                                 void * user_data);
static void process_data_package_sort(void * in_data, unsigned in_data_size,
                                      void * result, unsigned result_size,
                                      void * user_data);
static void finish_callback(void * results, void * user_data);
static void finish_callback_sort(void * results, void * user_data);


int compare_int (const void * a, const void * b) {
  return ( *(int*)a - *(int*)b );
}

struct user_data {

  unsigned num_work_packages;
  unsigned call_count;
  unsigned finish_was_called;
  int * results;
};

struct user_data_sort {

  unsigned num_work_packages;
  unsigned call_count;
  unsigned finish_was_called;
  int * results;
  unsigned * result_size;
  
  int (*compare)(const void * a, const void * b);
};

int main (void) {

  { // testing load balancer with one process

    //--------
    // setup
    //--------

    unsigned const num_procs = 1;

    struct communicator * comm[1];

    for (unsigned i = 0; i < num_procs; ++i)
      comm[i] = yac_local_comm_new();

    unsigned num_work_packages[1] = {5};
    unsigned data_package_size[1][5];
    unsigned result_size[1][5];
    int work_load[1][5][5] = {{{1,1,1,1,1},
                               {2,2,2,2,2},
                               {3,3,3,3,3},
                               {4,4,4,4,4},
                               {5,5,5,5,5}}};
    int results[1][5];

    for (unsigned i = 0; i < num_procs; ++i) {
      for (unsigned j = 0; j < num_work_packages[i]; ++j) {
        data_package_size[i][j] = 5 * sizeof(int);
        result_size[i][j] = sizeof(int);
      }
    }

    //---------------
    // process data
    //---------------

    struct yac_balance_load_handle * load_handle[1];

    struct user_data user_data[1];

    for (unsigned i = 0; i < num_procs; ++i) {
      user_data[i].call_count = 0;
      user_data[i].finish_was_called = 0;
      user_data[i].results = results[i];
      user_data[i].num_work_packages = num_work_packages[i];
      load_handle[i] =
        yac_balance_load(num_work_packages[i], data_package_size[i],
                         result_size[i], work_load[i], &(user_data[i]),
                         process_data_package, finish_callback, comm[i],
                         "balance load 1");
    }

    for (unsigned i = 0; i < num_procs; ++i)
      yac_balance_load_finish(load_handle[i]);

    //----------------
    // check results
    //----------------

    int ref_results[1][5] = {{5*1, 5*2, 5*3, 5*4, 5*5}};
    struct user_data ref_user_data[1] = {{.call_count = 5}};

    for (unsigned i = 0; i < num_procs; ++i) {

      for(unsigned j = 0; j < num_work_packages[i]; ++j) {

        if (ref_results[i][j] != results[i][j])
          PUT_ERR("wrong result\n");
      }

      if (!user_data[i].finish_was_called)
        PUT_ERR("finish was not called\n");

      if (ref_user_data[i].call_count != user_data[i].call_count)
        PUT_ERR("wrong call count\n");
    }

    //---------------
    // cleanup
    //---------------

    for (unsigned i = 0; i < num_procs; ++i)
      yac_free_communicator(comm[i]);
  }

  { // testing the load balancer with two processes

    //--------
    // setup
    //--------

    unsigned const num_procs = 2;

    struct communicator * comm[2];

    for (unsigned i = 0; i < 2; ++i)
      comm[i] = yac_local_comm_new();

    unsigned num_work_packages[2] = {5,3};
    unsigned data_package_size[2][5];
    unsigned result_size[2][5];
    int work_load[2][5][5] = {{{1,1,1,1,1},
                               {2,2,2,2,2},
                               {3,3,3,3,3},
                               {4,4,4,4,4},
                               {5,5,5,5,5}},
                              {{-1,-1,-1,-1,-1},
                               {-2,-2,-2,-2,-2},
                               {-3,-3,-3,-3,-3}}};
    int results[2][5];

    for (unsigned i = 0; i < num_procs; ++i) {
      for (unsigned j = 0; j < num_work_packages[i]; ++j) {
        data_package_size[i][j] = 5 * sizeof(int);
        result_size[i][j] = sizeof(int);
      }
    }

    //---------------
    // process data
    //---------------

    struct yac_balance_load_handle * load_handle[2];

    struct user_data user_data[2];

    for (unsigned i = 0; i < num_procs; ++i) {
      user_data[i].call_count = 0;
      user_data[i].finish_was_called = 0;
      user_data[i].results = results[i];
      user_data[i].num_work_packages = num_work_packages[i];
      load_handle[i] =
        yac_balance_load(num_work_packages[i], data_package_size[i],
                         result_size[i], work_load[i], &(user_data[i]),
                         process_data_package, finish_callback, comm[i],
                         "balance load 1");
    }

    for (unsigned i = 0; i < num_procs; ++i)
      yac_balance_load_finish(load_handle[i]);

    //----------------
    // check results
    //----------------

    int ref_results[2][5] = {{5*1, 5*2, 5*3, 5*4, 5*5},
                             {5*-1, 5*-2, 5*-3, -1, -1}};
    struct user_data ref_user_data[2] = {{.call_count = 4}, {.call_count = 4}};

    for (unsigned i = 0; i < num_procs; ++i) {

      for(unsigned j = 0; j < num_work_packages[i]; ++j) {

        if (ref_results[i][j] != results[i][j])
          PUT_ERR("wrong result\n");
      }

      if (!user_data[i].finish_was_called)
        PUT_ERR("finish was not called\n");

      if (ref_user_data[i].call_count != user_data[i].call_count)
        PUT_ERR("wrong call count\n");
    }

    //---------------
    // cleanup
    //---------------

    for (unsigned i = 0; i < num_procs; ++i)
      yac_free_communicator(comm[i]);
  }

  { // testing the load balancer with nine processes

    //--------
    // setup
    //--------

#define NUM_PROCS (9)

    struct communicator * comm[NUM_PROCS];

    for (unsigned i = 0; i < NUM_PROCS; ++i)
      comm[i] = yac_local_comm_new();

    unsigned num_work_packages[NUM_PROCS] = {6,3,0,7,0,7,0,2,8};
    unsigned data_package_size[NUM_PROCS][8];
    unsigned result_size[NUM_PROCS][8];
    int work_load[NUM_PROCS][8][5];
    int results[NUM_PROCS][8];

    for (unsigned i = 0, l = 1; i < NUM_PROCS; ++i) {
      for (unsigned j = 0; j < num_work_packages[i]; ++j, ++l) {
        data_package_size[i][j] = 5 * sizeof(int);
        result_size[i][j] = sizeof(int);
        for (unsigned k = 0; k < 5; ++k) {
          work_load[i][j][k] = l;
        }
      }
    }

    //---------------
    // process data
    //---------------

    struct yac_balance_load_handle * load_handle[NUM_PROCS];

    struct user_data user_data[NUM_PROCS];

    for (unsigned i = 0; i < NUM_PROCS; ++i) {
      user_data[i].call_count = 0;
      user_data[i].finish_was_called = 0;
      user_data[i].results = results[i];
      user_data[i].num_work_packages = num_work_packages[i];
      load_handle[i] =
        yac_balance_load(num_work_packages[i], data_package_size[i],
                         result_size[i], work_load[i], &(user_data[i]),
                         process_data_package, finish_callback, comm[i],
                         "balance load 2");
    }

    for (unsigned i = 0; i < NUM_PROCS; ++i)
      yac_balance_load_finish(load_handle[i]);

    //----------------
    // check results
    //----------------

    int ref_results[NUM_PROCS][8];
    unsigned max_num_call_count = 0;

    for (unsigned i = 0, k = 1; i < NUM_PROCS; ++i)
      for (unsigned j = 0; j < num_work_packages[i]; ++j, ++k)
        ref_results[i][j] = 5 * k;

    for (unsigned i = 0; i < NUM_PROCS; ++i)
      max_num_call_count += num_work_packages[i];
    max_num_call_count = (max_num_call_count + NUM_PROCS - 1) / NUM_PROCS;

    for (unsigned i = 0; i < NUM_PROCS; ++i) {

      for(unsigned j = 0; j < num_work_packages[i]; ++j) {

        if (ref_results[i][j] != results[i][j])
          PUT_ERR("wrong result\n");
      }

      if (!user_data[i].finish_was_called)
        PUT_ERR("finish was not called\n");

      if (max_num_call_count < user_data[i].call_count)
        PUT_ERR("call count too big\n");
    }

    //---------------
    // cleanup
    //---------------

    for (unsigned i = 0; i < NUM_PROCS; ++i)
      yac_free_communicator(comm[i]);

#undef NUM_PROCS
  }

  { // testing the static load balancer with "random" parameters

    srand(1);

    //--------
    // setup
    //--------

#define NUM_TESTS (100)
#define NUM_PROCS (50)
#define MAX_NUM_WORK_PACKAGES (100)
#define MAX_WORK_PACKAGE_SIZE (20)

    for (unsigned n = 0; n < NUM_TESTS; ++n) {

      struct communicator * comm[NUM_PROCS];
      unsigned num_procs = rand()%(NUM_PROCS+1);

      if (num_procs == 0) num_procs = 1;

      for (unsigned i = 0; i < num_procs; ++i)
        comm[i] = yac_local_comm_new();

      unsigned num_work_packages[NUM_PROCS];
      unsigned data_package_size[NUM_PROCS][MAX_NUM_WORK_PACKAGES];
      unsigned result_size[NUM_PROCS][MAX_NUM_WORK_PACKAGES];
      int work_load[NUM_PROCS][MAX_NUM_WORK_PACKAGES * MAX_WORK_PACKAGE_SIZE];
      int results[NUM_PROCS][MAX_NUM_WORK_PACKAGES][MAX_WORK_PACKAGE_SIZE];

      for (unsigned i = 0; i < num_procs; ++i) {

        num_work_packages[i] = rand()%(MAX_NUM_WORK_PACKAGES+1);

        for (unsigned j = 0, l = 0; j < num_work_packages[i]; ++j) {
          data_package_size[i][j] = (rand()%(MAX_WORK_PACKAGE_SIZE+1)) *
                                    sizeof(int);
          result_size[i][j] = data_package_size[i][j];

          for (unsigned k = 0; k < data_package_size[i][j] / sizeof(int); ++k, ++l)
            work_load[i][l] = rand()%(MAX_WORK_PACKAGE_SIZE+1);
        }
      }

      //---------------
      // process data
      //---------------

      struct yac_balance_load_handle * load_handle[NUM_PROCS];

      struct user_data_sort user_data[NUM_PROCS];

      for (unsigned i = 0; i < num_procs; ++i) {
        user_data[i].call_count = 0;
        user_data[i].finish_was_called = 0;
        user_data[i].results = &(results[i][0][0]);
        user_data[i].num_work_packages = num_work_packages[i];
        user_data[i].result_size = result_size[i];
        user_data[i].compare = compare_int;
        load_handle[i] =
          yac_balance_load(num_work_packages[i], data_package_size[i],
                           result_size[i], work_load[i], &(user_data[i]),
                           process_data_package_sort, finish_callback_sort,
                           comm[i], "balance load 3");
      }

      for (unsigned i = 0; i < num_procs; ++i)
        yac_balance_load_finish(load_handle[i]);

      //----------------
      // check results
      //----------------

      int ref_results[NUM_PROCS][MAX_NUM_WORK_PACKAGES][MAX_WORK_PACKAGE_SIZE];

      for (unsigned i = 0; i < num_procs; ++i) {

        for (unsigned j = 0, l = 0; j < num_work_packages[i]; ++j) {
          for (unsigned k = 0; k < data_package_size[i][j] / sizeof(int); ++k, ++l)
            ref_results[i][j][k] = work_load[i][l];

          qsort(ref_results[i][j], data_package_size[i][j] / sizeof(int), sizeof(int), compare_int);
        }
      }

      unsigned max_num_call_count = 0;

      for (unsigned i = 0; i < num_procs; ++i)
        for (unsigned j = 0; j < num_work_packages[i]; ++j)
          for (unsigned k = 0; k < data_package_size[i][j]/sizeof(int); ++k)
            if (results[i][j][k] < ref_results[i][j][k])
              PUT_ERR("invalid result\n");

      for (unsigned i = 0; i < num_procs; ++i)
        max_num_call_count += num_work_packages[i];
      max_num_call_count = (max_num_call_count + num_procs - 1) / num_procs;

      for (unsigned i = 0; i < num_procs; ++i) {

        if (!user_data[i].finish_was_called)
          PUT_ERR("finish was not called\n");

        if (max_num_call_count < user_data[i].call_count)
          PUT_ERR("call count too big\n");
      }

      //---------------
      // cleanup
      //---------------

      for (unsigned i = 0; i < num_procs; ++i)
        yac_free_communicator(comm[i]);
    }
  }

  yac_comm_finalize();

   return TEST_EXIT_CODE;
}

static void finish_callback_sort(void * results, void * user_data) {

  struct user_data_sort * data = (struct user_data_sort*)user_data;

  // copy the results
  for (unsigned i = 0; i < data->num_work_packages;
       results = (char*)results + data->result_size[i++])
    memcpy(data->results + MAX_WORK_PACKAGE_SIZE * i, results,
           data->result_size[i]);

  data->finish_was_called = 1;
}

#undef MAX_WORK_PACKAGE_SIZE
#undef MAX_NUM_WORK_PACKAGES
#undef NUM_PROCS

static void process_data_package(void * in_data, unsigned in_data_size,
                                 void * result, unsigned result_size,
                                 void * user_data) {

  if (in_data_size != 5 * sizeof(int))
    PUT_ERR("wrong in_data_size in process_data_package\n");
  if (result_size != sizeof(int))
    PUT_ERR("wrong result_size in process_data_package\n");

  *((int*)result) = 0;

  // compute the sum of the current in_data in the work package
  for (unsigned i = 0; i < 5; ++i)
    *((int*)result) += ((int*)in_data)[i];

  struct user_data * data = (struct user_data*)user_data;

  data->call_count++;
}

static void process_data_package_sort(void * in_data, unsigned in_data_size,
                                      void * result, unsigned result_size,
                                      void * user_data) {

  if (in_data_size != result_size)
    PUT_ERR("in_data_size != result_size\n");
  if (in_data_size % sizeof(int))
    PUT_ERR("invalid in_data_size\n");

  memcpy(result, in_data, in_data_size);
  
  struct user_data_sort * data = (struct user_data_sort*)user_data;

  qsort(result, in_data_size / sizeof(int), sizeof(int), data->compare);
  data->call_count++;
}

static void finish_callback(void * results, void * user_data) {

  struct user_data * data = (struct user_data*)user_data;

  // copy the results
  memcpy(data->results, results, data->num_work_packages * sizeof(int));

  data->finish_was_called = 1;
}
