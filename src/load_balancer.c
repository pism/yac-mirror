/**
 * @file load_balancer.c
 *
 * @copyright Copyright  (C)  2015 Moritz Hanke <hanke@dkrz.de>
 *
 * @version 1.0
 * @author Moritz Hanke <hanke@dkrz.de>
 */
/*
 * Keywords:
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler <rene.redler@mpimet.mpg.de>
 * URL: https://doc.redmine.dkrz.de/YAC/html/index.html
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
#include <string.h>
#include <math.h>

#include "load_balancer.h"
#include "ensure_array_size.h"
#include "utils.h"

//------------------------------------------------------------------------------
// static load balancer
// computes a static load distribution in the initialisation phase
//------------------------------------------------------------------------------


struct yac_balance_load_handle_tags {

  unsigned redistribution_pattern_header;
  unsigned redistribution_pattern;
  unsigned gather_num_data_packages;
  unsigned final_gather_num_data_packages;
  unsigned work_packages_header;
  unsigned work_packages;
  unsigned results;
};

struct yac_balance_load_handle {

  unsigned num_data_packages;
  unsigned * data_package_size;
  unsigned * result_size;
  void * user_data;
  void * in_data;
  yac_process_data_package_callback process_data_package_callback;
  yac_finish_processing_callback finish_callback;
  struct communicator * comm;

  unsigned gather_proc_step;

  struct {
    unsigned rank;
    unsigned num_data_packages;
  } * send_list, * recv_list;
  unsigned num_sends, num_recvs;

  struct yac_balance_load_handle_tags tags;
};

struct gather_data {

  struct yac_balance_load_handle * load_handle;
  unsigned * num_data_packages_per_rank;
  unsigned num_open_msgs;
};

struct redist_data {

  struct yac_balance_load_handle * load_handle;
  unsigned finish_count;
  void * results;
};

struct redist_data_results {

  struct redist_data * redist_data;
  unsigned num_data_packages;
  void * results;
};

struct recv_work_data {

  struct redist_data * redist_data;
  unsigned num_data_packages;
  unsigned * result_size;
  unsigned * data_package_size;
};

static void generate_tag_string(char * buf, size_t buffer_size,
                                char const * str_base_str,
                                char const * load_name,
                                char const * tag_str) {

  int ret_val;
  ret_val = snprintf(buf, buffer_size, "%s%s%s", str_base_str, load_name,
                     tag_str);

  if (ret_val < 0 || ret_val >= buffer_size)
     yac_internal_abort_message("ERROR(generate_tag_string): truncation",
                                __FILE__, __LINE__);
}

static struct yac_balance_load_handle_tags
generate_load_handle_tags(char const * load_name,
                                   struct communicator * comm) {

  char const
    * str_base_str                       = "balance load tags",
    * str_redistribution_pattern_header  = "redistribution pattern header",
    * str_redistribution_pattern         = "redistribution pattern",
    * str_gather_num_data_packages       = "gather num data packages",
    * str_final_gather_num_data_packages = "final gather nu data packages",
    * str_work_packages_header           = "work packages header",
    * str_work_packages                  = "work packages",
    * str_results                        = "results";

  unsigned max_tag_strlen;

  max_tag_strlen = strlen(str_redistribution_pattern_header);

  unsigned max_str_buf_size;

  max_str_buf_size = max_tag_strlen + strlen(str_base_str) +
                     strlen(load_name) + 1; // (+ 1)  for '\0'

  char * str_buf;

  str_buf = malloc(max_str_buf_size * sizeof(*str_buf));

  struct yac_balance_load_handle_tags tags;

  generate_tag_string(str_buf, max_str_buf_size, str_base_str, load_name,
                      str_redistribution_pattern_header);
  tags.redistribution_pattern_header = yac_get_unique_comm_tag(comm, str_buf);

  generate_tag_string(str_buf, max_str_buf_size, str_base_str, load_name,
                      str_redistribution_pattern);
  tags.redistribution_pattern = yac_get_unique_comm_tag(comm, str_buf);

  generate_tag_string(str_buf, max_str_buf_size, str_base_str, load_name,
                      str_gather_num_data_packages);
  tags.gather_num_data_packages = yac_get_unique_comm_tag(comm, str_buf);

  generate_tag_string(str_buf, max_str_buf_size, str_base_str, load_name,
                      str_final_gather_num_data_packages);
  tags.final_gather_num_data_packages = yac_get_unique_comm_tag(comm, str_buf);

  generate_tag_string(str_buf, max_str_buf_size, str_base_str, load_name,
                      str_work_packages_header);
  tags.work_packages_header = yac_get_unique_comm_tag(comm, str_buf);

  generate_tag_string(str_buf, max_str_buf_size, str_base_str, load_name,
                      str_work_packages);
  tags.work_packages = yac_get_unique_comm_tag(comm, str_buf);

  generate_tag_string(str_buf, max_str_buf_size, str_base_str, load_name,
                      str_results);
  tags.results = yac_get_unique_comm_tag(comm, str_buf);

  free(str_buf);

  return tags;
}

static int compare_uint (const void * a, const void * b)
{
  return ( *(unsigned*)a - *(unsigned*)b );
}

/**
 * computes redistribution of data packages (done on all gather processes)
 * sends results to all processes
 */
static void process_collected_num_data_packages_per_rank(
  struct gather_data * gather_data) {

  unsigned comm_rank = yac_get_comm_rank(gather_data->load_handle->comm);
  unsigned comm_size = yac_get_comm_size(gather_data->load_handle->comm);

  struct {
    unsigned from, to, count;
  } * redistribution = NULL, * redist_msgs = NULL, * curr_redist_msgs;
  unsigned redistribution_array_size = 0;
  unsigned redistribution_size = 0;

  // compute distribution of work load
  unsigned total_num_packages = 0;

  for (unsigned i = 0; i < comm_size; ++i)
    total_num_packages += gather_data->num_data_packages_per_rank[i];

  unsigned max_num_packages_per_rank =
    (total_num_packages + comm_size - 1) / comm_size;

  struct {
    unsigned num_data_packages;
    unsigned rank;
  } * work = malloc(comm_size * sizeof(*work));

  for (unsigned i = 0; i < comm_size; ++i) {

    work[i].rank = i;
    work[i].num_data_packages = gather_data->num_data_packages_per_rank[i];
  }

  qsort(work, comm_size, sizeof(*work), compare_uint);

  unsigned lower = 0, upper = comm_size - 1;
  while ((lower < upper) &&
         (work[upper].num_data_packages > max_num_packages_per_rank)) {

    ENSURE_ARRAY_SIZE(redistribution, redistribution_array_size,
                      redistribution_size + 1);

    redistribution[redistribution_size].from = work[upper].rank;
    redistribution[redistribution_size].to = work[lower].rank;
    redistribution[redistribution_size].count =
      MIN(max_num_packages_per_rank - work[lower].num_data_packages,
          work[upper].num_data_packages - max_num_packages_per_rank);

    work[upper].num_data_packages -= redistribution[redistribution_size].count;
    work[lower].num_data_packages += redistribution[redistribution_size].count;

    redistribution_size++;

    if (work[lower].num_data_packages >= max_num_packages_per_rank) ++lower;
    if (work[upper].num_data_packages <= max_num_packages_per_rank) --upper;
  }

  // count number of send/recv messages
  unsigned * num_msgs_per_rank =
    calloc(comm_size, sizeof(*num_msgs_per_rank));

  for (unsigned i = 0; i < redistribution_size; ++i) {
    num_msgs_per_rank[redistribution[i].from]++;
    num_msgs_per_rank[redistribution[i].to]++;
  }

  // get messages for all procs the local gather process is responsible for
  unsigned num_procs = MIN(gather_data->load_handle->gather_proc_step,
                           comm_size - comm_rank);

  unsigned * msg_prefix_sum = malloc(num_procs * sizeof(msg_prefix_sum));
  unsigned accum = 0;

  msg_prefix_sum[0] = 0;
  for (unsigned i = 0; i < num_procs; ++i) {
    msg_prefix_sum[i] = accum;
    accum += num_msgs_per_rank[comm_rank+i];
  }

  redist_msgs =
    malloc((msg_prefix_sum[num_procs-1] +
           num_msgs_per_rank[comm_rank+num_procs-1]) * sizeof(*redist_msgs));

  for (unsigned i = 0; i < redistribution_size; ++i) {
    unsigned ref_from = redistribution[i].from - comm_rank;
    unsigned ref_to = redistribution[i].to - comm_rank;
    if (ref_from < num_procs)
      redist_msgs[msg_prefix_sum[ref_from]++] = redistribution[i];
    if (ref_to < num_procs)
      redist_msgs[msg_prefix_sum[ref_to]++] = redistribution[i];
  }

  // send redistribution to all processes

  unsigned * send_buffer = NULL;
  unsigned send_buffer_size = 0;
  curr_redist_msgs = redist_msgs;

  for (unsigned i = 0; i < num_procs; ++i) {

    unsigned num_sends = 0;
    unsigned num_recvs = 0;
    unsigned num_msgs = num_msgs_per_rank[comm_rank + i];

    ENSURE_ARRAY_SIZE(send_buffer, send_buffer_size, 2 * num_msgs);

    for (unsigned j = 0; j < num_msgs; ++j) {
      if (curr_redist_msgs[j].from == comm_rank + i) {
        send_buffer[2 * num_sends + 0] = curr_redist_msgs[j].to;
        send_buffer[2 * num_sends + 1] = curr_redist_msgs[j].count;
        num_sends++;
      }
    }
    for (unsigned j = 0; j < num_msgs; ++j) {
      if (curr_redist_msgs[j].to == comm_rank + i) {
        send_buffer[2*(num_sends + num_recvs)+0] = curr_redist_msgs[j].from;
        send_buffer[2*(num_sends + num_recvs)+1] = curr_redist_msgs[j].count;
        num_recvs++;
      }
    }

    curr_redist_msgs += num_msgs;

    yac_comm_bsend(send_buffer, 2 * (num_sends + num_recvs), COMM_UINT,
                   comm_rank + i,
                   gather_data->load_handle->tags.redistribution_pattern,
                   gather_data->load_handle->comm);
    unsigned header[2] = {num_sends, num_recvs};
    yac_comm_bsend(header, 2, COMM_UINT,
                   comm_rank + i,
                   gather_data->load_handle->
                    tags.redistribution_pattern_header,
                   gather_data->load_handle->comm);
  }

  // clean up
  free(send_buffer);
  free(redist_msgs);
  free(msg_prefix_sum);
  free(num_msgs_per_rank);
  free(redistribution);
  free(work);
  free(gather_data->num_data_packages_per_rank);
  free(gather_data);
}

/**
 * called on gather processes
 * receives number of data packages from other gather process
 * @remark gather_data should not be used after
 *         process_collected_num_data_packages_per_rank has been called, because
 *         it is freed by this routine
 */
static void recv_num_data_packages_final_callback(struct communicator * comm,
                                                  struct comm_message msg,
                                                  void * user_data) {

  struct gather_data * gather_data = (struct gather_data*)user_data;

  memcpy(gather_data->num_data_packages_per_rank + msg.src_rank,
         msg.buffer, msg.count * sizeof(unsigned));

  // if all messages have been received
  if (!--(gather_data->num_open_msgs))
    process_collected_num_data_packages_per_rank(gather_data);
  else
    // set up receive for num_data_packages
    yac_comm_recv_callback(gather_data->load_handle->gather_proc_step,
                           COMM_UINT, COMM_ANYSOURCE,
                           gather_data->load_handle->
                             tags.final_gather_num_data_packages, comm,
                           gather_data, recv_num_data_packages_final_callback,
                           NULL, MSG_PRIO_HIGH);
}

/**
 * called on gather processes
 * receives number of data packages from a subset of the processes
 */
static void recv_num_data_packages_callback(struct communicator * comm,
                                            struct comm_message msg,
                                            void * user_data) {

  struct gather_data * gather_data = (struct gather_data*)user_data;

  gather_data->num_data_packages_per_rank[msg.src_rank] =
    *(unsigned*)msg.buffer;

  // if all messages have been received
  if (!--(gather_data->num_open_msgs)) {

    unsigned comm_rank = yac_get_comm_rank(comm);
    unsigned comm_size = yac_get_comm_size(comm);
    unsigned num_received_msgs =
      MIN(gather_data->load_handle->gather_proc_step, comm_size - comm_rank);

    unsigned num_gather_procs =
      (comm_size + gather_data->load_handle->gather_proc_step - 1) /
      gather_data->load_handle->gather_proc_step;

    gather_data->num_open_msgs = num_gather_procs - 1;

    // if there is only one gather process
    if (gather_data->num_open_msgs == 0) {
      process_collected_num_data_packages_per_rank(gather_data);
      return;
    }

    // for all gather processes
    for (unsigned i = 0; i < num_gather_procs; ++i) {

      // skip local process
      if (i * gather_data->load_handle->gather_proc_step == msg.dst_rank)
        continue;

      // send number of data packages per rank
      yac_comm_bsend(&(gather_data->num_data_packages_per_rank[msg.dst_rank]),
                     num_received_msgs, COMM_UINT,
                     i * gather_data->load_handle->gather_proc_step,
                     gather_data->load_handle->
                      tags.final_gather_num_data_packages, comm);
    }

    // set up receive for num_data_packages from other gather processes
    // (this has has to be done after the previous bsend, because within
    //  recv_num_data_packages_final_callback gather_data is freed)
    yac_comm_recv_callback(gather_data->load_handle->gather_proc_step,
                           COMM_UINT, COMM_ANYSOURCE,
                           gather_data->load_handle->
                             tags.final_gather_num_data_packages, comm,
                           gather_data, recv_num_data_packages_final_callback,
                           NULL, MSG_PRIO_HIGH);
  } else {
    // set up receive for num_data_packages
    yac_comm_recv_callback(1, COMM_UINT, COMM_ANYSOURCE,
                           gather_data->
                            load_handle->tags.gather_num_data_packages, comm,
                           gather_data, recv_num_data_packages_callback, NULL,
                           MSG_PRIO_HIGH);
  }
}

/**
 * decreases the finish counter of redist_data
 * once it reaches zero redist_data and load balancer is deallocated an the
 * finish_processing_callback of the user is called
 */
static void decrease_finish_count(struct redist_data * redist_data) {

  // if all data has been processed (local and remote data) and all results from
  // remote processes have been received
  if (!(--(redist_data->finish_count))) {

    if (redist_data->load_handle->finish_callback != NULL)
      redist_data->load_handle->finish_callback(redist_data->results, redist_data->load_handle->user_data);

    // the load_handle is deallocated in yac_balance_load_finish, where we need
    // it for the wait calls
    free(redist_data->load_handle->send_list);
    free(redist_data->load_handle->recv_list);
    free(redist_data->load_handle->data_package_size);
    free(redist_data->load_handle->result_size);
    free(redist_data->results);
    free(redist_data);
  }
}

/**
 * receives results from remote process
 */
static void recv_results_callback(struct communicator * comm,
                                  struct comm_message msg,
                                  void * user_data) {

  struct redist_data_results * redist_data_results =
    (struct redist_data_results*)user_data;

  memcpy(redist_data_results->results, msg.buffer, msg.count);

  decrease_finish_count(redist_data_results->redist_data);

  free(redist_data_results);
}

/**
 * send work packages of the local data to remote processes and set up receive
 * for the results
 */
static void send_work(struct redist_data * redist_data) {

  unsigned num_packages_processed_remotely = 0;

  for (unsigned i = 0; i < redist_data->load_handle->num_sends; ++i)
    num_packages_processed_remotely +=
      redist_data->load_handle->send_list[i].num_data_packages;

  if (num_packages_processed_remotely == 0) return;

  void * results = redist_data->results;
  void * in_data = redist_data->load_handle->in_data;
  unsigned * result_size = redist_data->load_handle->result_size +
                           redist_data->load_handle->num_data_packages -
                            num_packages_processed_remotely;
  unsigned * data_package_size = redist_data->load_handle->data_package_size +
                                 redist_data->load_handle->num_data_packages -
                                 num_packages_processed_remotely;

  for (unsigned i = 0; i < (redist_data->load_handle->num_data_packages -
                            num_packages_processed_remotely); ++i) {

    results = ((char*)results) + redist_data->load_handle->result_size[i];
    in_data = ((char*)in_data) + redist_data->load_handle->data_package_size[i];
  }

  unsigned * header_msg = NULL;
  unsigned header_msg_size = 0;

  for (unsigned i = 0; i < redist_data->load_handle->num_sends; ++i) {

    struct redist_data_results * redist_data_results =
      malloc(1 * sizeof(*redist_data_results));

    redist_data_results->redist_data = redist_data;
    redist_data_results->results = results;
    redist_data_results->num_data_packages =
      redist_data->load_handle->send_list[i].num_data_packages;

    unsigned recv_results_size = 0;
    unsigned send_in_data_size = 0;

    for (unsigned j = 0;
         j < redist_data->load_handle->send_list[i].num_data_packages; ++j) {

      recv_results_size += result_size[j];
      send_in_data_size += data_package_size[j];
    }

    // set up receive for results
    yac_comm_recv_callback(
      recv_results_size, COMM_BYTE,
      redist_data->load_handle->send_list[i].rank,
      redist_data->load_handle->tags.results,
      redist_data->load_handle->comm, redist_data_results,
      recv_results_callback, NULL, MSG_PRIO_LOW);

    ENSURE_ARRAY_SIZE(
      header_msg, header_msg_size,
      2 * redist_data->load_handle->send_list[i].num_data_packages);

    memcpy(header_msg, data_package_size,
           redist_data->load_handle->send_list[i].num_data_packages *
           sizeof(*header_msg));
    memcpy(header_msg +
           redist_data->load_handle->send_list[i].num_data_packages,
           result_size,
           redist_data->load_handle->send_list[i].num_data_packages *
           sizeof(*header_msg));

    // send header message
    yac_comm_bsend(header_msg, 2 *
                   redist_data->load_handle->send_list[i].num_data_packages,
                   COMM_UINT, redist_data->load_handle->send_list[i].rank,
                   redist_data->load_handle->tags.work_packages_header,
                   redist_data->load_handle->comm);

    // send data packages
    yac_comm_bsend(in_data, send_in_data_size, COMM_BYTE,
                   redist_data->load_handle->send_list[i].rank,
                   redist_data->load_handle->tags.work_packages,
                   redist_data->load_handle->comm);

    result_size += redist_data->load_handle->send_list[i].num_data_packages;
    data_package_size +=
      redist_data->load_handle->send_list[i].num_data_packages;
    results = (char*)(results) + recv_results_size;
    in_data = (char*)in_data + send_in_data_size;
  }

  free(header_msg);
}

/**
 * receives work packages from remote process
 */
static void recv_work_packages_callback(struct communicator * comm,
                                        struct comm_message msg,
                                        void * user_data) {

  struct recv_work_data * recv_work_data = (struct recv_work_data*)user_data;

  unsigned total_results_size = 0;

  for (unsigned i = 0; i < recv_work_data->num_data_packages; ++i)
    total_results_size += recv_work_data->result_size[i];

  void * results = malloc(total_results_size);
  void * curr_results = results;

  struct redist_data * redist_data = recv_work_data->redist_data;

  // process remote data
  for (unsigned i = 0; i < recv_work_data->num_data_packages; ++i) {

    redist_data->load_handle->process_data_package_callback(
      msg.buffer, recv_work_data->data_package_size[i],
      curr_results, recv_work_data->result_size[i],
      redist_data->load_handle->user_data);

    msg.buffer = (char*)(msg.buffer) + recv_work_data->data_package_size[i];
    curr_results = (char*)(curr_results) + recv_work_data->result_size[i];
  }

  // return results
  yac_comm_bsend(results, total_results_size, COMM_BYTE, msg.src_rank,
                 redist_data->load_handle->tags.results, comm);

  free(results);
  free(recv_work_data->data_package_size);
  free(recv_work_data);

  decrease_finish_count(redist_data);
}

/**
 * receives work packages from remote process
 */
static void recv_work_packages_header_callback(
  struct communicator * comm, struct comm_message msg, void * user_data) {

  struct recv_work_data * recv_work_data = (struct recv_work_data*)user_data;

  memcpy(recv_work_data->data_package_size, msg.buffer,
         recv_work_data->num_data_packages *
         sizeof(*recv_work_data->data_package_size));
  memcpy(recv_work_data->result_size, ((char*)msg.buffer) +
         recv_work_data->num_data_packages *
         sizeof(*recv_work_data->data_package_size),
         recv_work_data->num_data_packages *
         sizeof(*recv_work_data->data_package_size));

  unsigned in_data_size = 0;

  for(unsigned i = 0; i < recv_work_data->num_data_packages; ++i)
    in_data_size += recv_work_data->data_package_size[i];

  yac_comm_recv_callback(
    in_data_size, COMM_BYTE, msg.src_rank,
    recv_work_data->redist_data->load_handle->tags.work_packages,
    comm, recv_work_data, recv_work_packages_callback, NULL, MSG_PRIO_MIDDLE);
}

/**
 * set up receive for work packages from remote processes
 */
static void recv_work(struct redist_data * redist_data) {

  for (unsigned i = 0; i < redist_data->load_handle->num_recvs; ++i) {

    struct recv_work_data * recv_work_data =
      malloc(1 * sizeof(*recv_work_data));

    recv_work_data->redist_data = redist_data;
    recv_work_data->data_package_size =
      malloc(2 * redist_data->load_handle->recv_list[i].num_data_packages *
             sizeof(*recv_work_data->data_package_size));
    recv_work_data->result_size =
      recv_work_data->data_package_size +
      redist_data->load_handle->recv_list[i].num_data_packages;
    recv_work_data->num_data_packages =
      redist_data->load_handle->recv_list[i].num_data_packages;

    yac_comm_recv_callback(
      2 * redist_data->load_handle->recv_list[i].num_data_packages, COMM_UINT,
      redist_data->load_handle->recv_list[i].rank,
      redist_data->load_handle->tags.work_packages_header,
      redist_data->load_handle->comm, recv_work_data,
      recv_work_packages_header_callback, NULL, MSG_PRIO_MIDDLE);
  }
}

/**
 * processes local data
 */
static void process_local_data(struct redist_data * redist_data) {

  unsigned num_packages_processed_locally =
    redist_data->load_handle->num_data_packages;

  for (unsigned i = 0; i < redist_data->load_handle->num_sends; ++i)
    num_packages_processed_locally -=
      redist_data->load_handle->send_list[i].num_data_packages;

  void * curr_results = redist_data->results;
  void * curr_in_data = redist_data->load_handle->in_data;

  // process data
  for (unsigned i = 0; i < num_packages_processed_locally; ++i) {

    redist_data->load_handle->process_data_package_callback(
      curr_in_data, redist_data->load_handle->data_package_size[i],
      curr_results, redist_data->load_handle->result_size[i],
      redist_data->load_handle->user_data);

    curr_in_data = (char*)(curr_in_data) +
                   redist_data->load_handle->data_package_size[i];
    curr_results = (char*)(curr_results) +
                   redist_data->load_handle->result_size[i];
  }

  decrease_finish_count(redist_data);
}

static void process_data(struct yac_balance_load_handle * load_handle) {
  
  unsigned total_result_size = 0;

  for (unsigned i = 0; i < load_handle->num_data_packages; ++i)
    total_result_size += load_handle->result_size[i];

  struct redist_data * redist_data = malloc(1 * sizeof(*redist_data));

  redist_data->load_handle = load_handle;
  redist_data->results = malloc(total_result_size *
                                load_handle->num_data_packages);
  redist_data->finish_count = load_handle->num_sends +
                              load_handle->num_recvs + 1 + 1;
                              // + 1 for data processed locally
                              // + 1 to ensure that redist_data is not freed
                              //     before process_local_data is called

  // send local data packages to other processes and set up receive for their
  // results
  send_work(redist_data);

  // set up receive for data packages from other processes, results are
  // automatically returned
  recv_work(redist_data);

  // processes local data (exclude data that is distributed to other ranks)
  process_local_data(redist_data);

  decrease_finish_count(redist_data);
}

static void recv_redistribution_pattern_cont_callback(
  struct communicator * comm, struct comm_message msg, void * user_data) {

  struct yac_balance_load_handle * load_handle =
    (struct yac_balance_load_handle*)user_data;

  unsigned * recv_buffer = (unsigned*)(msg.buffer);

  // generate send and recv lists
  load_handle->send_list =
    malloc(load_handle->num_sends * sizeof(*(load_handle->send_list)));
  load_handle->recv_list =
    malloc(load_handle->num_recvs * sizeof(*(load_handle->recv_list)));

  for (unsigned i = 0; i < load_handle->num_sends; ++i) {
    load_handle->send_list[i].rank = recv_buffer[2 * i + 0];
    load_handle->send_list[i].num_data_packages = recv_buffer[2 * i + 1];
  }

  for (unsigned i = 0; i < load_handle->num_recvs; ++i) {
    load_handle->recv_list[i].rank =
      recv_buffer[2 * (load_handle->num_sends + i) + 0];
    load_handle->recv_list[i].num_data_packages =
      recv_buffer[2 * (load_handle->num_sends + i) + 1];
  }

  process_data(load_handle);
}

/**
 * receives the redistribution pattern
 */
static void recv_redistribution_pattern_callback(struct communicator * comm,
                                                 struct comm_message msg,
                                                 void * user_data) {

  struct yac_balance_load_handle * load_handle =
    (struct yac_balance_load_handle*)user_data;

  load_handle->num_sends = ((unsigned*)(msg.buffer))[0];
  load_handle->num_recvs = ((unsigned*)(msg.buffer))[1];

  yac_comm_recv_callback(2 * (load_handle->num_sends + load_handle->num_recvs),
                         COMM_UINT, msg.src_rank,
                         load_handle->tags.redistribution_pattern, comm,
                         user_data, recv_redistribution_pattern_cont_callback,
                         NULL, MSG_PRIO_HIGH);
}

struct yac_balance_load_handle *
yac_balance_load(unsigned num_data_packages,
                      unsigned * data_package_size,
                      unsigned * result_size,
                      void * in_data,
                      void * user_data,
                      yac_process_data_package_callback
                        process_data_package_callback,
                      yac_finish_processing_callback finish_callback,
                      struct communicator * comm,
                      char const * load_name) {

  struct yac_balance_load_handle * load_handle =
    malloc(1 * sizeof(*load_handle));

  load_handle->num_data_packages = num_data_packages;
  load_handle->data_package_size =
    malloc(num_data_packages * sizeof(*load_handle->data_package_size));
  memcpy(load_handle->data_package_size, data_package_size,
         num_data_packages * sizeof(*load_handle->data_package_size));
  load_handle->result_size =
    malloc(num_data_packages * sizeof(*load_handle->result_size));
  memcpy(load_handle->result_size, result_size,
         num_data_packages * sizeof(*load_handle->result_size));
  load_handle->user_data = user_data;
  load_handle->in_data = in_data;
  load_handle->process_data_package_callback = process_data_package_callback;
  load_handle->finish_callback = finish_callback;
  load_handle->comm = comm;
  load_handle->tags = generate_load_handle_tags(load_name, comm);

  // compute roles of processes

  unsigned comm_rank = yac_get_comm_rank(comm);
  unsigned comm_size = yac_get_comm_size(comm);

  load_handle->gather_proc_step = (unsigned)sqrtf((float)comm_size);

  // send num_data_packages to intermediate process

  yac_comm_bsend(&num_data_packages, 1, COMM_UINT,
                 comm_rank - (comm_rank%load_handle->gather_proc_step),
                 load_handle->tags.gather_num_data_packages, comm);

  // if this is a gather process
  if (!(comm_rank % load_handle->gather_proc_step)) {

    struct gather_data * gather_data = malloc(1 * sizeof(*gather_data));

    gather_data->load_handle = load_handle;
    gather_data->num_open_msgs = MIN(load_handle->gather_proc_step,
                                     comm_size - comm_rank);
    gather_data->num_data_packages_per_rank =
      malloc(comm_size * sizeof(*gather_data->num_data_packages_per_rank));

    // set up receive for num_data_packages
    yac_comm_recv_callback(1, COMM_UINT, COMM_ANYSOURCE,
                           load_handle->tags.gather_num_data_packages, comm,
                           gather_data, recv_num_data_packages_callback, NULL,
                           MSG_PRIO_HIGH);
  }

  // set up receive for local load redistribution pattern
  yac_comm_recv_callback(2, COMM_UINT, COMM_ANYSOURCE,
                         load_handle->tags.redistribution_pattern_header,
                         comm, load_handle,
                         recv_redistribution_pattern_callback, NULL,
                         MSG_PRIO_HIGH);

  return load_handle;
}

/*
 * blocks until all data has been processed and the finish callback routine has
 * been called
 * deallocates the handle at the end
 */
void yac_balance_load_finish(struct yac_balance_load_handle * load_handle) {

  // ensure that the initialisation phase is finished
  while(
    yac_comm_wait(load_handle->comm,
                  load_handle->tags.gather_num_data_packages) ||
    yac_comm_wait(load_handle->comm,
                  load_handle->tags.final_gather_num_data_packages) ||
    yac_comm_wait(load_handle->comm,
                  load_handle->tags.redistribution_pattern_header) ||
    yac_comm_wait(load_handle->comm,
                  load_handle->tags.redistribution_pattern) ||
    // wait until all data from remote processes has been received and processed
    yac_comm_wait(load_handle->comm,
                  load_handle->tags.work_packages_header) ||
    yac_comm_wait(load_handle->comm,
                  load_handle->tags.work_packages) ||
    // wait for results from remote processes
    yac_comm_wait(load_handle->comm,
                  load_handle->tags.results));

  free(load_handle);
}
