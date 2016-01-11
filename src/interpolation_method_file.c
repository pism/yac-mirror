/**
 * @file interpolation_method_file.c
 *
 * @copyright Copyright  (C)  2015 Moritz Hanke <hanke@dkrz.de>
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

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#ifdef HAVE_C_NETCDF
#include <netcdf.h>
#endif

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "interpolation_method.h"
#include "interpolation_method_file.h"
#include "interpolation_plan.h"
#include "grid_search.h"
#include "global_search.h"
#include "ensure_array_size.h"
#include "utils.h"

static void
do_search_interpolation_method_file(struct interpolation_method ** method,
                                    struct interpolation_plan_element ** plan_stack,
                                    int * global_ids, double * x_coordinates,
                                    double * y_coordinates,
                                    enum yac_location tgt_location,
                                    unsigned num_points,
                                    unsigned * num_interpolated_points,
                                    struct interpolation_method_data_request ** data_request);
static void
enddef_interpolation_method_file(struct interpolation_method ** method);
static void
get_source_exchange_data_interpolation_method_file(
   struct interpolation_method ** method,
   struct interpolation_method_data_request *** data_request);
static void
delete_interpolation_method_file(struct interpolation_method * method);
static struct global_search *
get_global_search(struct interpolation_method * method);
static void
set_finish_callback(struct interpolation_method * method,
                    void (*callback)(void * user_data),
                    void * user_data);

static struct interpolation_method_vtable
   interpolation_method_file_vtable = {do_search_interpolation_method_file,
                                       enddef_interpolation_method_file,
                                       get_source_exchange_data_interpolation_method_file,
                                       delete_interpolation_method_file,
                                       get_global_search,
                                       set_finish_callback};

struct interpolation_method_file_tags {

  unsigned tgt_indices_alltoall;
  unsigned src_indices_alltoall_cell;
  unsigned src_indices_alltoall_corner;
  unsigned src_indices_alltoall_edge;
  unsigned tgt_location_bcast;
  unsigned link_data_alltoall_1;
  unsigned link_data_alltoall_2;
  unsigned results_alltoall;
};

struct link_data {
  int src_idx, tgt_idx;
  unsigned rank, points_idx;
  double weight;
};

struct link_data_reorder {
  int src_idx;
  unsigned points_idx;
  unsigned orig_pos;
};

struct dist_link_data {
  struct link_data * links;
  unsigned count;
  enum yac_location tgt_location;
};

struct index_data {
  int index;
  unsigned rank;
};

struct dist_index_data {
  struct index_data * data;
  unsigned count;
  enum yac_location location;
};

struct intermediate_method_file_data {

  struct interpolation_method_file * method_file;
  struct communicator * comm;
  struct dist_link_data dist_link_data;
  struct dist_index_data * dist_src_indices;
  unsigned num_locations;
};

struct interpolation_method_file {

  struct interpolation_method_vtable * vtable;
  void (*finish_callback)(void * user_data);
  void * finish_user_data;
  struct global_search * search;
  struct domain * domain;
  enum yac_location * src_locations;
  unsigned num_pointsets;
  struct interpolation_method_file_tags tags;

  struct interpolation_method ** method_stack;
  struct interpolation_plan_element ** plan_stack;
  int * global_tgt_ids;
  double * x_coordinates;
  double * y_coordinates;
  unsigned num_global_tgt_ids;
  unsigned * num_interpolated_points;
  struct interpolation_method_data_request ** data_request;

  struct dist_index_data dist_tgt_indices;
  struct dist_link_data dist_link_data;
};

struct tgt_reorder_data {
  unsigned rank;
  int index;
  double x, y;
};

static void generate_tag_string(char * buf, size_t buffer_size,
                                char const * tag_base_str,
                                char const * source_comp_name,
                                char const * target_comp_name,
                                char const * source_domain_name,
                                char const * target_domain_name,
                                char const * file_name,
                                char const * stack_name,
                                int unique_interpolation_method_id,
                                char const * tag_str) {

   int ret_val;
   ret_val = snprintf(buf, buffer_size, "%s%s%s%s%s%s%s%d%s", tag_base_str,
                      source_comp_name, target_comp_name, source_domain_name,
                      target_domain_name, file_name, stack_name,
                      unique_interpolation_method_id, tag_str);

   if (ret_val < 0 || ret_val >= buffer_size)
      yac_internal_abort_message("ERROR(generate_tag_string): truncation",
                                 __FILE__, __LINE__);
}

static void
generate_interpolation_method_file_tag(
  struct interpolation_method_file * method, char const * stack_name,
  char const * file_name, struct interpolation_method_file_tags * tags) {

   char const * str_base_str                   = "interpolation method file";

   char const * str_tgt_indices_alltoall        = "target indices alltoall";
   char const * str_src_indices_alltoall_cell   = "source indices alltoall cell";
   char const * str_src_indices_alltoall_corner = "source indices alltoall corner";
   char const * str_src_indices_alltoall_edge   = "source indices alltoall edge";
   char const * str_tgt_location_bcast          = "target location bcast";
   char const * str_link_data_alltoall_1        = "link data alltoall 1";
   char const * str_link_data_alltoall_2        = "link_data alltoall 2";
   char const * str_results_alltoall            = "results alltoall";

   struct global_search * search;

   search = get_global_search((struct interpolation_method *)method);

   struct communicator * comm;

   comm = yac_get_domain_comm(yac_get_local_domain(search));

   char const * source_comp_name = yac_get_local_component_name(search);
   char const * target_comp_name = yac_get_remote_component_name(search);

   char const * source_domain_name = yac_get_local_domain_name(search);
   char const * target_domain_name = yac_get_remote_domain_name(search);

   unsigned max_tag_strlen;

   max_tag_strlen = strlen(str_src_indices_alltoall_corner);

   unsigned max_str_buf_size;

   max_str_buf_size = max_tag_strlen + strlen(str_base_str) +
                      strlen(source_comp_name) + strlen(target_comp_name) +
                      strlen(source_domain_name) + strlen(target_domain_name) +
                      strlen(file_name) + strlen(stack_name) + 10 + 10 + 1;
                                                        // (+ 10) for points_idx
                                                        // (+ 10) for unique_method_id
                                                        // (+ 1)  for '\0'

   char * str_buf;

   str_buf = malloc(max_str_buf_size * sizeof(*str_buf));

   generate_tag_string(str_buf, max_str_buf_size, str_base_str,
                       source_comp_name, target_comp_name, source_domain_name,
                       target_domain_name, file_name, stack_name,
                       yac_get_unique_id_interpolation_method(
                        (struct interpolation_method *)method),
                       str_tgt_indices_alltoall);
   tags->tgt_indices_alltoall = yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str,
                       source_comp_name, target_comp_name, source_domain_name,
                       target_domain_name, file_name, stack_name,
                       yac_get_unique_id_interpolation_method(
                        (struct interpolation_method *)method),
                       str_src_indices_alltoall_cell);
   tags->src_indices_alltoall_cell = yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str,
                       source_comp_name, target_comp_name, source_domain_name,
                       target_domain_name, file_name, stack_name,
                       yac_get_unique_id_interpolation_method(
                        (struct interpolation_method *)method),
                       str_src_indices_alltoall_corner);
   tags->src_indices_alltoall_corner = yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str,
                       source_comp_name, target_comp_name, source_domain_name,
                       target_domain_name, file_name, stack_name,
                       yac_get_unique_id_interpolation_method(
                        (struct interpolation_method *)method),
                       str_src_indices_alltoall_edge);
   tags->src_indices_alltoall_edge = yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str,
                       source_comp_name, target_comp_name, source_domain_name,
                       target_domain_name, file_name, stack_name,
                       yac_get_unique_id_interpolation_method(
                        (struct interpolation_method *)method),
                       str_tgt_location_bcast);
   tags->tgt_location_bcast = yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str,
                       source_comp_name, target_comp_name, source_domain_name,
                       target_domain_name, file_name, stack_name,
                       yac_get_unique_id_interpolation_method(
                        (struct interpolation_method *)method),
                       str_link_data_alltoall_1);
   tags->link_data_alltoall_1 = yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str,
                       source_comp_name, target_comp_name, source_domain_name,
                       target_domain_name, file_name, stack_name,
                       yac_get_unique_id_interpolation_method(
                        (struct interpolation_method *)method),
                       str_link_data_alltoall_2);
   tags->link_data_alltoall_2 = yac_get_unique_comm_tag(comm, str_buf);

   generate_tag_string(str_buf, max_str_buf_size, str_base_str,
                       source_comp_name, target_comp_name, source_domain_name,
                       target_domain_name, file_name, stack_name,
                       yac_get_unique_id_interpolation_method(
                        (struct interpolation_method *)method),
                       str_results_alltoall);
   tags->results_alltoall = yac_get_unique_comm_tag(comm, str_buf);

   free(str_buf);
}

static inline unsigned
compute_bucket(int value, unsigned num_buckets) {
  return (value / 128) % num_buckets;
}

static int compare_link_data_tgt_idx (const void* a, const void* b) {
  
  if (((struct link_data*)a)->tgt_idx != ((struct link_data*)b)->tgt_idx)
    return (((struct link_data*)a)->tgt_idx - ((struct link_data*)b)->tgt_idx);
  else if ((((struct link_data*)a)->src_idx != ((struct link_data*)b)->src_idx))
    return (((struct link_data*)a)->src_idx - ((struct link_data*)b)->src_idx);
  else
    return (((struct link_data*)a)->weight > ((struct link_data*)b)->weight) -
           (((struct link_data*)a)->weight < ((struct link_data*)b)->weight);
}

static int compare_link_data_src_idx (const void* a, const void* b) {

  if (((struct link_data*)a)->points_idx != ((struct link_data*)b)->points_idx)
    return (((struct link_data*)a)->points_idx -
            ((struct link_data*)b)->points_idx);
  else
    return (((struct link_data*)a)->src_idx - ((struct link_data*)b)->src_idx);
}

static int compare_link_data_rank (const void* a, const void* b) {

  return (((struct link_data*)a)->rank - ((struct link_data*)b)->rank);
}

#ifdef HAVE_C_NETCDF
static void handle_error(int status) {
  const char *err_string;
  err_string = nc_strerror(status);
  printf ("%s \n", err_string);
  if (status != NC_NOERR) {
    exit(EXIT_FAILURE);
  }
}
#endif

static void
read_link_data(struct link_data ** links, unsigned * num_links,
               enum yac_location * src_locations,
               enum yac_location * tgt_location, unsigned num_pointsets,
               char const * src_grid_name, char const * tgt_grid_name,
               char const * file_name, struct communicator * comm) {

  unsigned comm_rank = yac_get_comm_rank(comm);
  unsigned comm_size = yac_get_comm_size(comm);

  // compute which procs do io
  unsigned io_proc_step = (unsigned)sqrtf((float)comm_size);
  unsigned num_io_procs = (comm_size + io_proc_step - 1) / io_proc_step;
  unsigned is_io_proc = !(comm_rank % io_proc_step);

  if (!is_io_proc) {
    *links = NULL;
    *num_links = 0;
    *tgt_location = LOC_INVALID;
    return;
  }

#ifdef HAVE_C_NETCDF

  //\todo use parallel netcdf if available

  unsigned io_idx = comm_rank / io_proc_step;

  int ncid, status;
  status = nc_open(file_name, NC_NOWRITE, &ncid);
  if (status != NC_NOERR) handle_error(status);

  // global attributes
  size_t grid_name_len;
  char * grid_name;
  status = nc_inq_attlen(ncid, NC_GLOBAL, "src_grid_name", &grid_name_len);
  if (status != NC_NOERR) handle_error(status);
  grid_name = malloc(grid_name_len + 1);
  grid_name[grid_name_len] = '\0';
  status = nc_get_att_text(ncid, NC_GLOBAL, "src_grid_name", grid_name);
  if (status != NC_NOERR) handle_error(status);
  if ((strlen(src_grid_name) != grid_name_len) ||
      strncmp(src_grid_name, grid_name, grid_name_len)) {
    if (io_idx == 0)
      fprintf(stderr, "grid name: %s (weight file) %s (interface)\n",
              grid_name, src_grid_name);
    yac_internal_abort_message(
      "ERROR(read_link_data): source grid name from weight file does not match "
      "with the one provided through the interface\n", __FILE__, __LINE__);
  }

  free(grid_name);

  status = nc_inq_attlen(ncid, NC_GLOBAL, "dst_grid_name", &grid_name_len);
  if (status != NC_NOERR) handle_error(status);
  grid_name = malloc(grid_name_len + 1);
  grid_name[grid_name_len] = '\0';
  status = nc_get_att_text(ncid, NC_GLOBAL, "dst_grid_name", grid_name);
  if (status != NC_NOERR) handle_error(status);
  if ((strlen(tgt_grid_name) != grid_name_len) ||
      strncmp(tgt_grid_name, grid_name, grid_name_len)) {
    if (io_idx == 0)
      fprintf(stderr, "grid name: %s (weight file) %s (interface)\n",
              grid_name, tgt_grid_name);
    yac_internal_abort_message(
      "ERROR(read_link_data): target grid name from weight file does not match "
      "with the one provided through the interface\n", __FILE__, __LINE__);
  }

  free(grid_name);

  int dimid;
  size_t num_wgts;
  status = nc_inq_dimid(ncid, "num_wgts", &dimid);
  if (status != NC_NOERR) handle_error(status);
  status = nc_inq_dimlen(ncid, dimid, &num_wgts);
  if (status != NC_NOERR) handle_error(status);
  if (num_wgts != 1)
      yac_internal_abort_message("ERROR(read_link_data): YAC only supports "
                                 "num_wgts == 1\n", __FILE__, __LINE__);

  // get number of links from file
  size_t num_links_in_file;
  status = nc_inq_dimid(ncid, "num_links", &dimid);
  if (status != NC_NOERR) handle_error(status);
  status = nc_inq_dimlen(ncid, dimid, &num_links_in_file);
  if (status != NC_NOERR) handle_error(status);
  if (num_links_in_file == 0)
      yac_internal_abort_message("ERROR(read_link_data): no links defined",
                                 __FILE__, __LINE__);

  // get number of pointsets
  size_t tmp_num_pointsets;
  status = nc_inq_dimid(ncid, "num_src_fields", &dimid);
  if (status != NC_NOERR) handle_error(status);
  status = nc_inq_dimlen(ncid, dimid, &tmp_num_pointsets);
  if (status != NC_NOERR) handle_error(status);
  if (tmp_num_pointsets == 0)
      yac_internal_abort_message("ERROR(read_link_data): no point sets in file\n",
                                 __FILE__, __LINE__);
  if (tmp_num_pointsets != num_pointsets) {
    if (io_idx == 0) fprintf(stderr, "number of source fields from file: %d "
                             "interface: %d\n", tmp_num_pointsets, num_pointsets);
    yac_internal_abort_message("ERROR(read_link_data): number of source "
                               "fields in file do not match with the number "
                               "provided through the interface\n",
                               __FILE__, __LINE__);
  }

  // get max location string length from file
  size_t max_loc_str_len;
  status = nc_inq_dimid(ncid, "max_loc_str_len", &dimid);
  if (status != NC_NOERR) handle_error(status);
  status = nc_inq_dimlen(ncid, dimid, &max_loc_str_len);
  if (status != NC_NOERR) handle_error(status);
  if (max_loc_str_len != YAC_MAX_LOC_STR_LEN)
      yac_internal_abort_message("ERROR(read_link_data): wrong max location "
                                 "string length in weight file", __FILE__,
                                 __LINE__);

  int var_id;

  // get source locations
  enum yac_location * tmp_src_locations =
    malloc(num_pointsets * sizeof(*tmp_src_locations));
  status = nc_inq_varid(ncid, "src_locations", &var_id);
  if (status != NC_NOERR) handle_error(status);

  for (unsigned i = 0; i < num_pointsets; ++i) {

    char loc_str[YAC_MAX_LOC_STR_LEN];

    size_t str_start[2] = {i, 0};
    size_t str_count[2] = {1, YAC_MAX_LOC_STR_LEN};

    status = nc_get_vara_text(ncid, var_id, str_start, str_count, loc_str);
    if (status != NC_NOERR) handle_error(status);

    tmp_src_locations[i] = yac_str2loc(loc_str);
  }

  for (unsigned i = 0; i < num_pointsets; ++i) {

    if (tmp_src_locations[i] != src_locations[i]) {

      if (io_idx == 0) {
        fprintf(stderr, "source locations:\n"
                        "%*s : %*s\n",
                        MAX(strlen("weight file"), YAC_MAX_LOC_STR_LEN),
                        "weight file",
                        MAX(strlen("interface"), YAC_MAX_LOC_STR_LEN),
                        "interface");
        for (unsigned i = 0; i < num_pointsets; ++i) {
          
          fprintf(stderr, "%*s : %*s\n",
                  MAX(strlen("weight file"), YAC_MAX_LOC_STR_LEN),
                  yac_loc2str(tmp_src_locations[i]),
                  MAX(strlen("interface"), YAC_MAX_LOC_STR_LEN),
                  yac_loc2str(src_locations[i]));
        }
      }

      yac_internal_abort_message("ERROR(read_link_data): source locations in "
                                 "file do not match with the locations "
                                 "provided through the interface\n",
                                 __FILE__, __LINE__);
    }
  }

  free(tmp_src_locations);

  // get target location
  status = nc_inq_varid(ncid, "dst_location", &var_id);
  {
    char loc_str[YAC_MAX_LOC_STR_LEN];
    status = nc_get_var_text(ncid, var_id, loc_str);
    if (status != NC_NOERR) handle_error(status);
    *tgt_location = yac_str2loc(loc_str);
  }

  // get number of links per pointset
  int * num_links_per_pointset =
    malloc(num_pointsets * sizeof(*num_links_per_pointset));
  status = nc_inq_varid(ncid, "num_links_per_src_field", &var_id);
  if (status != NC_NOERR) handle_error(status);
  status = nc_get_var_int(ncid, var_id, num_links_per_pointset);
  if (status != NC_NOERR) handle_error(status);

  unsigned local_size = (num_links_in_file + num_io_procs - 1) / num_io_procs;

  size_t offset = MIN(local_size * io_idx, num_links_in_file);
  size_t count = MAX(MIN(local_size, num_links_in_file - local_size * io_idx), 0);

  *num_links = count;

  *links = malloc(count * sizeof(**links));

  if (count > 0) {
    unsigned points_idx = 0, points_idx_offset = 0;
    while ((points_idx < num_pointsets) &&
           (points_idx_offset + num_links_per_pointset[points_idx] < offset)) {

      points_idx_offset += num_links_per_pointset[points_idx];
      ++points_idx;
    };
    if (points_idx >= num_pointsets)
      yac_internal_abort_message(
        "ERROR(read_link_data): problem in num_links_per_src_field", __FILE__,
        __LINE__);
    {
      unsigned k = 0;
      unsigned pointset_off = offset - points_idx_offset;
      for (; (points_idx < num_pointsets) && (k < count);
           pointset_off = 0, ++points_idx) {

        for (; (pointset_off < num_links_per_pointset[points_idx]) && (k < count);
             ++pointset_off, ++k) {
          (*links)[k].points_idx = points_idx;
        }
      }
    }
  }
  free(num_links_per_pointset);

  // get links
  int * address = malloc(count * sizeof(*address));
  status = nc_inq_varid(ncid, "src_address", &var_id);
  if (status != NC_NOERR) handle_error(status);
  status = nc_get_vara_int(ncid, var_id, &offset, &count, address);
  if (status != NC_NOERR) handle_error(status);
  for (unsigned i = 0; i < count; ++i)
    (*links)[i].src_idx = address[i] - 1;

  status = nc_inq_varid(ncid, "dst_address", &var_id);
  if (status != NC_NOERR) handle_error(status);
  status = nc_get_vara_int(ncid, var_id, &offset, &count, address);
  if (status != NC_NOERR) handle_error(status);
  for (unsigned i = 0; i < count; ++i)
    (*links)[i].tgt_idx = address[i] - 1;
  free(address);

  double * weights = malloc(count * sizeof(*weights));

  status = nc_inq_varid(ncid, "remap_matrix", &var_id);
  if (status != NC_NOERR) handle_error(status);
  size_t offsets[2] = {offset, 0};
  size_t counts[2] = {count, 1};
  status = nc_get_vara_double(ncid, var_id, offsets, counts, weights);
  if (status != NC_NOERR) handle_error(status);
  for (size_t i = 0; i < count; ++i)
    (*links)[i].weight = weights[i];

  free(weights);

  status = nc_close(ncid);
  if (status != NC_NOERR) handle_error(status);

#else // HAVE_C_NETCDF
  yac_internal_abort_message("ERROR(read_link_data): HAVE_C_NETCDF not defined",
                             __FILE__, __LINE__);
#endif
}

static void
reorder_target_points(struct interpolation_method_file * method_file,
                      unsigned * flags, unsigned * num_interpolated_points,
                      unsigned * num_remaining_points) {

  unsigned tmp_num_interpolated_points = 0;
  unsigned tmp_num_remaining_points = 0;

  for (unsigned i = 0; i < method_file->num_global_tgt_ids; ++i) {

    switch (flags[i]) {

      case (0):
        ++tmp_num_remaining_points;
        break;
      case ((unsigned)-1):
        break;
      default:
        ++tmp_num_interpolated_points;
    };
  }

  *num_interpolated_points = tmp_num_interpolated_points;
  *num_remaining_points = tmp_num_remaining_points;

  unsigned new_num_global_tgt_ids =
    tmp_num_remaining_points + tmp_num_interpolated_points;
  int * new_global_tgt_ids =
    malloc(new_num_global_tgt_ids * sizeof(*new_global_tgt_ids));
  unsigned have_coordinates = (method_file->x_coordinates != NULL) &&
                              (method_file->y_coordinates != NULL);
  double * new_x_coordinates =
    (have_coordinates)?
    (malloc(new_num_global_tgt_ids * sizeof(*new_x_coordinates))):(NULL);
  double * new_y_coordinates =
    (have_coordinates)?
    (malloc(new_num_global_tgt_ids * sizeof(*new_y_coordinates))):(NULL);

  unsigned interp_offset = 0;
  unsigned remaining_offset = tmp_num_interpolated_points;

  for (unsigned i = 0; i < method_file->num_global_tgt_ids; ++i) {

    switch (flags[i]) {

      case (0):
        new_global_tgt_ids[remaining_offset] = method_file->global_tgt_ids[i];
        if (have_coordinates) {
          new_x_coordinates[remaining_offset] = method_file->x_coordinates[i];
          new_y_coordinates[remaining_offset] = method_file->y_coordinates[i];
        }
        ++remaining_offset;
        break;
      case ((unsigned)-1):
        break;
      default:
        new_global_tgt_ids[interp_offset] = method_file->global_tgt_ids[i];
        if (have_coordinates) {
          new_x_coordinates[interp_offset] = method_file->x_coordinates[i];
          new_y_coordinates[interp_offset] = method_file->y_coordinates[i];
        }
        flags[interp_offset] = flags[i];
        ++interp_offset;
    };
  }

  method_file->num_global_tgt_ids = new_num_global_tgt_ids;
  memcpy(method_file->global_tgt_ids, new_global_tgt_ids,
         new_num_global_tgt_ids * sizeof(*method_file->global_tgt_ids));
  if (have_coordinates) {
    memcpy(method_file->x_coordinates, new_x_coordinates,
           new_num_global_tgt_ids * sizeof(*method_file->x_coordinates));
    memcpy(method_file->y_coordinates, new_y_coordinates,
           new_num_global_tgt_ids * sizeof(*method_file->y_coordinates));
  }

  free(new_global_tgt_ids);
  free(new_x_coordinates);
  free(new_y_coordinates);
}

static int compare_link_data_reorder (const void* a, const void* b) {

  if (((struct link_data_reorder*)a)->points_idx !=
      ((struct link_data_reorder*)b)->points_idx)
    return (((struct link_data_reorder*)a)->points_idx -
            ((struct link_data_reorder*)b)->points_idx);
  return ((struct link_data_reorder*)a)->src_idx - ((struct link_data_reorder*)b)->src_idx;
}

/**
 * determines for all given local source indices the matching subdomain id and
 * local id
 * for all local source indices the respective rank is set to -1
 * the subdomain_ids of remote source indices is set to -1
 */
static void
lookup_local_global_src_ids(struct link_data * links, unsigned num_links,
                            unsigned rank, struct domain * domain,
                            enum yac_location * locations, unsigned num_pointsets,
                            unsigned * subdomain_ids,
                            unsigned * local_src_ids) {

  if (num_links == 0) return;

  unsigned num_local_src_indices = 0;

  struct link_data_reorder * links_reorder =
    malloc(num_links * sizeof(*links_reorder));

  for (unsigned i = 0; i < num_links; ++i) {

    if (links[i].rank == rank) {

      links_reorder[num_local_src_indices].src_idx = links[i].src_idx;
      links_reorder[num_local_src_indices].points_idx = links[i].points_idx;
      links_reorder[num_local_src_indices].orig_pos = i;
      num_local_src_indices++;
      links[i].rank = -1;
    } else
      subdomain_ids[i] = -1;
  }

  if (num_local_src_indices == 0) {
    free(links_reorder);
    return;
  }

  qsort(links_reorder, num_local_src_indices, sizeof(*links_reorder),
        compare_link_data_reorder);

  unsigned * num_local_points_per_pointset =
    calloc(num_pointsets, sizeof(*num_local_points_per_pointset));
  int * src_indices = malloc(num_local_src_indices * sizeof(*src_indices));

  for (unsigned i = 0; i < num_local_src_indices; ++i) {

    src_indices[i] = links_reorder[i].src_idx;
    num_local_points_per_pointset[links_reorder[i].points_idx]++;
  }

  unsigned num_subdomains = yac_get_num_subdomains(domain);

  unsigned * matching_ids_idx = malloc(num_local_src_indices *
                                       sizeof(*matching_ids_idx));
  unsigned * temp_local_src_ids = malloc(num_local_src_indices *
                                         sizeof(*temp_local_src_ids));
  unsigned num_matching_ids;

  for (unsigned i = 0, offset = 0; i < num_pointsets;
       offset += num_local_points_per_pointset[i++]) {

    for (unsigned j = 0; j < num_subdomains; ++j) {

      yac_match_global_ids(domain, j, locations[i], src_indices + offset,
                           num_local_points_per_pointset[i], NULL,
                           matching_ids_idx, &num_matching_ids,
                           temp_local_src_ids, 0);

      for (unsigned k = 0; k < num_matching_ids; ++k) {
        unsigned orig_pos =
          links_reorder[offset + matching_ids_idx[k]].orig_pos;
        subdomain_ids[orig_pos] = j;
        local_src_ids[orig_pos] = temp_local_src_ids[k];
      }
    }
  }

  free(temp_local_src_ids);
  free(matching_ids_idx);
  free(src_indices);
  free(num_local_points_per_pointset);
  free(links_reorder);
}

static void
generate_data_request(struct interpolation_method_file * method_file,
                      struct link_data * links, unsigned num_links,
                      unsigned * local_src_ids,
                      unsigned * num_remote_points_per_pointset) {

  // initialise data request
  method_file->data_request[0] =
    malloc(method_file->num_pointsets * sizeof(*(method_file->data_request[0])));
  struct interpolation_method_data_request * data_request =
    method_file->data_request[0];

  for (unsigned i = 0; i < method_file->num_pointsets; ++i) {

    data_request[i].num_values = 0;
    data_request[i].global_ids = NULL;
    data_request[i].ranks = NULL;
    num_remote_points_per_pointset[i] = 0;
  }

  unsigned total_remote_src_indices = 0;

  for (unsigned i = 0; i < num_links; ++i) {

    if (links[i].points_idx >= method_file->num_pointsets)
      yac_internal_abort_message(
        "ERROR(generate_data_request): points_idx to big", __FILE__, __LINE__);

    if (links[i].rank != -1) ++total_remote_src_indices;
  }

  if (total_remote_src_indices == 0) return;

  int * remote_src_indices = malloc(total_remote_src_indices *
                                    sizeof(*remote_src_indices));
  unsigned * remote_src_indices_orig_pos =
    malloc(total_remote_src_indices * sizeof(*remote_src_indices_orig_pos));

  for (unsigned i = 0, j = 0; i < num_links; ++i) {
    if (links[i].rank != -1) {
      remote_src_indices[j] = links[i].src_idx;
      remote_src_indices_orig_pos[j] = i;
      ++j;
    }
  }

  yac_quicksort_index(remote_src_indices, total_remote_src_indices,
                      (int*)remote_src_indices_orig_pos);

  unsigned * ranks = malloc(total_remote_src_indices * sizeof(*ranks));
  unsigned * points_idx = malloc(total_remote_src_indices * sizeof(*points_idx)); 

  unsigned num_unique_src_indices = 1;
  local_src_ids[remote_src_indices_orig_pos[0]] = 0;
  ranks[0] = links[remote_src_indices_orig_pos[0]].rank;
  points_idx[0] = links[remote_src_indices_orig_pos[0]].points_idx;
  num_remote_points_per_pointset[
    links[remote_src_indices_orig_pos[0]].points_idx]++;

  for (unsigned i = 1; i < total_remote_src_indices; ++i) {

    if (remote_src_indices[i] != remote_src_indices[i-1]) {

      remote_src_indices[num_unique_src_indices] =  remote_src_indices[i];
      ranks[num_unique_src_indices] =
        links[remote_src_indices_orig_pos[i]].rank;
      points_idx[num_unique_src_indices] =
        links[remote_src_indices_orig_pos[i]].points_idx;
      num_remote_points_per_pointset[
        links[remote_src_indices_orig_pos[i]].points_idx]++;

      local_src_ids[remote_src_indices_orig_pos[i]] = num_unique_src_indices++;
    } else {
      local_src_ids[remote_src_indices_orig_pos[i]] =
        num_unique_src_indices - 1;
    }
  }

  free(remote_src_indices_orig_pos);

  for (unsigned i = 0; i < method_file->num_pointsets; ++i) {

    unsigned num_values = num_remote_points_per_pointset[i];

    if (num_values > 0) {

      data_request[i].num_values = 0;
      data_request[i].global_ids =
        malloc(num_values * sizeof(*(data_request[i].global_ids)));
      data_request[i].ranks =
        malloc(num_values * sizeof(*(data_request[i].ranks)));
    }
  }

  for (unsigned i = 0; i < num_unique_src_indices; ++i) {

    unsigned curr_points_idx = points_idx[i];
    data_request[curr_points_idx].global_ids[
      data_request[curr_points_idx].num_values] = remote_src_indices[i];
    data_request[curr_points_idx].ranks[
      data_request[curr_points_idx].num_values] = ranks[i];
    data_request[curr_points_idx].num_values++;
  }

  free(remote_src_indices);
  free(ranks);
  free(points_idx);
}

/**
 * generates the interpolation plan based on the results \n
 * uses a wpointsum as for the interpolation plan
 */
static struct interpolation_plan_element *
generate_interpolation_plan(struct interpolation_method_file * method_file,
                            struct link_data * links, unsigned num_links,
                            unsigned * flags, unsigned * subdomain_ids,
                            unsigned * local_src_ids,
                            unsigned * num_remote_points_per_pointset) {

  if (num_links == 0) return NULL;

  unsigned * src_indices = malloc(3 * num_links * sizeof(*src_indices));

  for (unsigned i = 0; i < num_links; ++i) {

    // for remote points subdomain_ids is -1 and local_src_ids contains
    // an entry matching the data_request
    src_indices[3 * i + 0] = subdomain_ids[i] + 1;
    src_indices[3 * i + 1] = links[i].points_idx;
    src_indices[3 * i + 2] = local_src_ids[i];
  }

  struct interpolation_plan_element * plan = malloc(1 * sizeof(*plan));
  double * weights = malloc(num_links * sizeof(*weights));

  for (unsigned i = 0; i < num_links; ++i) weights[i] = links[i].weight;

  yac_init_interpolation_plan_element_wpointsum(
    plan, *(method_file->num_interpolated_points), src_indices, flags, weights,
    num_remote_points_per_pointset, method_file->num_pointsets);

  free(weights);
  free(src_indices);

  return plan;
}

static void
results_alltoall_callback(struct communicator * comm, struct comm_message msg,
                          void * user_data) {

  struct interpolation_method_file * method_file =
    (struct interpolation_method_file *)user_data;

  unsigned link_pack_size = yac_comm_pack_size(2, COMM_INT, comm) +
                            yac_comm_pack_size(2, COMM_UINT, comm) +
                            yac_comm_pack_size(1, COMM_DBLE, comm);
  unsigned uint_pack_size = yac_comm_pack_size(1, COMM_UINT, comm);

  unsigned num_links = (msg.count - method_file->num_global_tgt_ids *
                        uint_pack_size) / link_pack_size;

  unsigned * flags = malloc(method_file->num_global_tgt_ids * sizeof(*flags));
  struct link_data * links = malloc(num_links * sizeof(*links));

  int offset = 0, position;
  unsigned link_idx = 0;

  // unpack results
  for (unsigned i = 0; i < method_file->num_global_tgt_ids; ++i) {

    position = offset;

    yac_comm_unpack(msg.buffer, msg.count, &position, flags + i, 1, COMM_UINT,
                    comm);

    offset += uint_pack_size;

    if (flags[i] == (unsigned)-1) continue;

    offset += flags[i] * link_pack_size;

    for (unsigned j = 0; j < flags[i]; ++j, ++link_idx) {

      yac_comm_unpack(msg.buffer, msg.count, &position,
                      &(links[link_idx].src_idx), 1, COMM_INT, comm);
      yac_comm_unpack(msg.buffer, msg.count, &position,
                      &(links[link_idx].tgt_idx), 1, COMM_INT, comm);
      yac_comm_unpack(msg.buffer, msg.count, &position,
                      &(links[link_idx].rank), 1, COMM_UINT, comm);
      yac_comm_unpack(msg.buffer, msg.count, &position,
                      &(links[link_idx].points_idx), 1, COMM_UINT, comm);
      yac_comm_unpack(msg.buffer, msg.count, &position,
                      &(links[link_idx].weight), 1, COMM_DBLE, comm);
    }
  }

  //--------------------------------------------------------------------
  // reorder global target indices and their coordinates (if available)
  // target points that can be interpolated first, then points that
  // cannot be interpolated. Points that are interpolated by other
  // source processes are ignored
  //--------------------------------------------------------------------
  unsigned num_remaining_points;
  reorder_target_points(method_file, flags,
                        method_file->num_interpolated_points,
                        &num_remaining_points);

  // subdomain id for each source point required for the interpolation
  unsigned * subdomain_ids = malloc(num_links * sizeof(*subdomain_ids));
  // local index for each source point required for the interpolation
  unsigned * local_src_ids = malloc(num_links * sizeof(*local_src_ids));

  //--------------------------------------------------------------------
  // the link data contains only global ids
  // we now determine the local indices and subdomain ids of all
  // source points that are locally available
  //--------------------------------------------------------------------
  lookup_local_global_src_ids(links, num_links, yac_get_comm_rank(comm),
                              method_file->domain, method_file->src_locations,
                              method_file->num_pointsets, subdomain_ids,
                              local_src_ids);

  //--------------------------------------------------------------------
  // generate data request and prepare local indices
  //--------------------------------------------------------------------
  unsigned * num_remote_points_per_pointset =
    malloc(method_file->num_pointsets * sizeof(*num_remote_points_per_pointset));
  generate_data_request(method_file, links, num_links, local_src_ids,
                        num_remote_points_per_pointset);
  //--------------------------------------------------------------------
  // generate interpolation plan
  //--------------------------------------------------------------------
  method_file->plan_stack[0] =
    generate_interpolation_plan(method_file, links, num_links, flags,
                                subdomain_ids, local_src_ids,
                                num_remote_points_per_pointset);
  if (method_file->plan_stack[0] != NULL) method_file->plan_stack++;
  free(num_remote_points_per_pointset);
  free(local_src_ids);
  free(subdomain_ids);
  free(links);
  free(flags);

  //--------------------------------------------------------------------
  // call next interpolation in interpolation stack
  //--------------------------------------------------------------------
  struct interpolation_method ** method_stack = method_file->method_stack+1;
  struct interpolation_plan_element ** plan_stack = method_file->plan_stack;
  unsigned * num_interpolated_points = method_file->num_interpolated_points+1;
  double * x_coordinates = method_file->x_coordinates;
  double * y_coordinates = method_file->y_coordinates;
  int * global_ids = method_file->global_tgt_ids +
                     *(method_file->num_interpolated_points);

  if (x_coordinates != NULL)
     x_coordinates += *(method_file->num_interpolated_points);
  if (y_coordinates != NULL)
     y_coordinates += *(method_file->num_interpolated_points);

  // call next interpolation method on stack
  if (*method_stack != NULL)
     (*method_stack)->vtable->do_search(
        method_stack, plan_stack, global_ids, x_coordinates, y_coordinates,
        method_file->dist_tgt_indices.location, num_remaining_points,
        num_interpolated_points, method_file->data_request+1);

  if (method_file->finish_callback != NULL)
    method_file->finish_callback(method_file->finish_user_data);
}

static void
process_tgt_requests(struct interpolation_method_file * method_file) {

  struct communicator * comm = yac_get_domain_comm(method_file->domain);
  unsigned comm_size = yac_get_comm_size(comm);

  if (method_file->dist_link_data.tgt_location !=
      method_file->dist_tgt_indices.location) {

    if (yac_get_comm_rank(comm) == 0)
        fprintf(stderr, "target location: %s (weight file) %s (interface)\n",
                yac_loc2str(method_file->dist_link_data.tgt_location),
                yac_loc2str(method_file->dist_tgt_indices.location));
    yac_internal_abort_message("ERROR(process_tgt_requests): target location "
                               "in file does not match with the location "
                               "provided through the interface\n",
                               __FILE__, __LINE__);
  }

  unsigned req_idx, link_idx = 0;
  unsigned num_links = method_file->dist_link_data.count;
  unsigned num_req = method_file->dist_tgt_indices.count;
  struct index_data * tgt_req = method_file->dist_tgt_indices.data;
  struct link_data * links = method_file->dist_link_data.links;
  unsigned * send_size_per_rank =
    calloc(comm_size, sizeof(*send_size_per_rank));
  unsigned * flags = calloc(num_req, sizeof(*flags));

  unsigned link_pack_size = yac_comm_pack_size(2, COMM_INT, comm) +
                            yac_comm_pack_size(2, COMM_UINT, comm) +
                            yac_comm_pack_size(1, COMM_DBLE, comm);
  unsigned uint_pack_size = yac_comm_pack_size(1, COMM_UINT, comm);

  int prev_tgt_idx = (num_req > 0)?(tgt_req[0].index-1):(-1);

  // count the number of links per requested target index
  // if a target index is requestes by more than one process, count the links
  // only for one process, that the link count to -1 for the other processes
  for (req_idx = 0; (req_idx < num_req) && (link_idx < num_links); ++req_idx) {

    int tgt_idx = tgt_req[req_idx].index;
    unsigned rank = tgt_req[req_idx].rank;

    send_size_per_rank[rank] += uint_pack_size;

    if (prev_tgt_idx == tgt_idx) {

      flags[req_idx] = (unsigned)-1;
      continue;
    }

    while ((link_idx < num_links) &&
           (links[link_idx].tgt_idx < tgt_idx)) ++link_idx;

    while ((link_idx < num_links) &&
           (links[link_idx].tgt_idx == tgt_idx)) {

      flags[req_idx]++;
      ++link_idx;
    }

    if (flags[req_idx] > 0) prev_tgt_idx = tgt_idx;

    send_size_per_rank[rank] += flags[req_idx] * link_pack_size;
  }

  // process remainder
  for (; req_idx < num_req; ++req_idx) {

    send_size_per_rank[tgt_req[req_idx].rank] += uint_pack_size;
    flags[req_idx] = (prev_tgt_idx == tgt_req[req_idx].index)?((unsigned)-1):(0);
  }

  unsigned * prefix_sum = malloc(comm_size * sizeof(*prefix_sum));
  unsigned send_buffer_size = send_size_per_rank[comm_size - 1];

  prefix_sum[0] = 0;
  for (unsigned i = 1; i < comm_size; ++i) {
    send_buffer_size += send_size_per_rank[i-1];
    prefix_sum[i] = prefix_sum[i-1] + send_size_per_rank[i-1];
  }

  void * send_buffer = malloc(send_buffer_size);

  // pack answers
  link_idx = 0;
  for (unsigned req_idx = 0; req_idx < num_req; ++req_idx) {

    unsigned rank = tgt_req[req_idx].rank;
    int tgt_idx = tgt_req[req_idx].index;

    int position = prefix_sum[rank];
    prefix_sum[rank] += uint_pack_size +
                        ((flags[req_idx] != (unsigned)-1)?
                           (flags[req_idx] * link_pack_size):(0));

    yac_comm_pack(flags + req_idx, 1, COMM_UINT, send_buffer,
                  send_buffer_size, &position, comm);

    if (flags[req_idx] == (unsigned)-1) continue;

    while ((link_idx < num_links) &&
           (tgt_idx != tgt_req[req_idx].index)) ++link_idx;

    for (unsigned i = 0; i < flags[req_idx]; ++i, ++link_idx) {

      yac_comm_pack(&(links[link_idx].src_idx), 1, COMM_INT, send_buffer,
                    send_buffer_size, &position, comm);
      yac_comm_pack(&(links[link_idx].tgt_idx), 1, COMM_INT, send_buffer,
                    send_buffer_size, &position, comm);
      yac_comm_pack(&(links[link_idx].rank), 1, COMM_UINT, send_buffer,
                    send_buffer_size, &position, comm);
      yac_comm_pack(&(links[link_idx].points_idx), 1, COMM_UINT, send_buffer,
                    send_buffer_size, &position, comm);
      yac_comm_pack(&(links[link_idx].weight), 1, COMM_DBLE, send_buffer,
                    send_buffer_size, &position, comm);
    }
  }

  free(prefix_sum);
  free(flags);

  // distribute results
  yac_comm_alltoallv_callback(send_buffer, send_size_per_rank, COMM_PACKED,
                              method_file->tags.results_alltoall, comm,
                              method_file, results_alltoall_callback,
                              MSG_PRIO_LOW);

  free(send_buffer);
  free(send_size_per_rank);
  free(links);
  free(tgt_req);
  method_file->dist_link_data.count = (unsigned)-1;
  method_file->dist_tgt_indices.count = (unsigned)-1;
}

static void
remove_invalid_links(struct link_data * link_data, unsigned * num_links) {

  unsigned old_num_links = *num_links;
  unsigned flag = 0;

  // check for links for which not all requires source points are available
  // -> mark them
  for (unsigned i = 0; i < old_num_links; ++i) {

    // if the source point for the link is not available on any source process
    if (link_data[i].rank == (unsigned)-1) {

      flag = 1;

      int tgt_idx = link_data[i].tgt_idx;

      // mark all links with the same target index as: "to be removed"
      for (unsigned j = i - 1;
           (j < old_num_links) && (link_data[j].tgt_idx == tgt_idx); --j)
        link_data[j].rank = -1;
      for (++i;(i < old_num_links) && (link_data[i].tgt_idx == tgt_idx); ++i)
        link_data[i].rank = -1;
      --i;
    }
  }

  // if there are invalid links
  if (flag) {
    unsigned new_num_links = 0;

    for (unsigned i = 0; i < old_num_links; ++i) {

      if (link_data[i].rank == (unsigned)-1) continue;

      if (new_num_links != i) link_data[new_num_links] = link_data[i];
      ++new_num_links;
    }

    *num_links = new_num_links;
  }
}

static void
link_data_alltoall_2_callback(struct communicator * comm,
                              struct comm_message msg, void * user_data) {

  struct interpolation_method_file * method_file = 
    (struct interpolation_method_file *)user_data;

  unsigned link_pack_size = yac_comm_pack_size(2, COMM_INT, comm) +
                            yac_comm_pack_size(2, COMM_UINT, comm) +
                            yac_comm_pack_size(1, COMM_DBLE, comm);

  unsigned num_links = msg.count / link_pack_size;

  method_file->dist_link_data.links =
    malloc(num_links * sizeof(*method_file->dist_link_data.links));

  int position, offset = 0;

  for (unsigned i = 0; i < num_links; ++i) {

    position = offset;

    yac_comm_unpack(msg.buffer, msg.count, &position,
                    &(method_file->dist_link_data.links[i].src_idx), 1,
                    COMM_INT, comm);
    yac_comm_unpack(msg.buffer, msg.count, &position,
                    &(method_file->dist_link_data.links[i].tgt_idx), 1,
                    COMM_INT, comm);
    yac_comm_unpack(msg.buffer, msg.count, &position,
                    &(method_file->dist_link_data.links[i].rank), 1,
                    COMM_UINT, comm);
    yac_comm_unpack(msg.buffer, msg.count, &position,
                    &(method_file->dist_link_data.links[i].points_idx), 1,
                    COMM_UINT, comm);
    yac_comm_unpack(msg.buffer, msg.count, &position,
                    &(method_file->dist_link_data.links[i].weight), 1,
                    COMM_DBLE, comm);

    offset += link_pack_size;
  }

  // sort links based on target indices
  qsort(method_file->dist_link_data.links, num_links,
        sizeof(*method_file->dist_link_data.links), compare_link_data_tgt_idx);

  // remove links for target points for which at least one source point is not
  // available
  remove_invalid_links(method_file->dist_link_data.links, &num_links);

  method_file->dist_link_data.count = num_links;

  // if the target requests and target location (from file) have already been
  // distributed
  if ((method_file->dist_tgt_indices.count != (unsigned)-1) &&
      (method_file->dist_link_data.tgt_location != LOC_INVALID))
    process_tgt_requests(method_file);
}

static void
finalise_dist_link_data(struct intermediate_method_file_data * temp_data) {

  unsigned link_idx = 0;
  unsigned num_locations = temp_data->num_locations;
  unsigned num_links = temp_data->dist_link_data.count;
  struct link_data * links = temp_data->dist_link_data.links;

  // sort links based on location and source indices
  qsort(temp_data->dist_link_data.links, num_links,
        sizeof(*temp_data->dist_link_data.links), compare_link_data_src_idx);

  // determine owners of the source indices of all links
  while (link_idx < num_links) {

    unsigned curr_points_idx = links[link_idx].points_idx;
    unsigned location_idx;
    for (location_idx = 0; location_idx < temp_data->num_locations;
         ++location_idx)
      if (temp_data->dist_src_indices[location_idx].location ==
          temp_data->method_file->src_locations[curr_points_idx]) break;

    if (temp_data->dist_src_indices[location_idx].location !=
        temp_data->method_file->src_locations[curr_points_idx])
      yac_internal_abort_message(
        "ERROR(finalise_dist_link_data): invalid location", 
        __FILE__, __LINE__);

    unsigned src_idx = 0;
    unsigned num_src_indices = temp_data->dist_src_indices[location_idx].count;
    struct index_data * src_indices =
      temp_data->dist_src_indices[location_idx].data;

    while ((src_idx < num_src_indices) && (link_idx < num_links) &&
           (curr_points_idx == links[link_idx].points_idx)) {

      if (src_indices[src_idx].index < links[link_idx].src_idx) {
        src_idx++;
      } else if (src_indices[src_idx].index == links[link_idx].src_idx) {
        links[link_idx].rank = src_indices[src_idx].rank;
        link_idx++;
      } else {
        links[link_idx].rank = -1; // no process has the respective source index
        link_idx++;
      }
    }

    if ((link_idx < num_links) &&
        (curr_points_idx == links[link_idx].points_idx)) break;
  }

  for (; link_idx < num_links; ++link_idx)
    links[link_idx].rank = -1; // no process has the respective source index

  struct communicator * comm =
    yac_get_domain_comm(temp_data->method_file->domain);
  unsigned comm_size = yac_get_comm_size(comm);

  unsigned link_pack_size = yac_comm_pack_size(2, COMM_INT, comm) +
                            yac_comm_pack_size(2, COMM_UINT, comm) +
                            yac_comm_pack_size(1, COMM_DBLE, comm);

  unsigned * send_size_per_rank =
    calloc(comm_size, sizeof(*send_size_per_rank));

  for (unsigned i = 0; i < num_links; ++i) {
    unsigned rank = compute_bucket(links[i].tgt_idx, comm_size);
    send_size_per_rank[rank] += link_pack_size;
  }

  unsigned * prefix_sum = malloc(comm_size * sizeof(*prefix_sum));

  prefix_sum[0] = 0;
  for (unsigned i = 1; i < comm_size; ++i)
    prefix_sum[i] = prefix_sum[i-1] + send_size_per_rank[i-1];

  unsigned send_buffer_size = num_links * link_pack_size;
  void * send_buffer = malloc(send_buffer_size);

  // pack links into the send buffer
  for (unsigned i = 0; i < num_links; ++i) {

    unsigned rank = compute_bucket(links[i].tgt_idx, comm_size);
    int position = prefix_sum[rank];
    prefix_sum[rank] += link_pack_size;

    yac_comm_pack(&(links[i].src_idx), 1, COMM_INT, send_buffer,
                  send_buffer_size, &position, comm);
    yac_comm_pack(&(links[i].tgt_idx), 1, COMM_INT, send_buffer,
                  send_buffer_size, &position, comm);
    yac_comm_pack(&(links[i].rank), 1, COMM_UINT, send_buffer,
                  send_buffer_size, &position, comm);
    yac_comm_pack(&(links[i].points_idx), 1, COMM_UINT, send_buffer,
                  send_buffer_size, &position, comm);
    yac_comm_pack(&(links[i].weight), 1, COMM_DBLE, send_buffer,
                  send_buffer_size, &position, comm);
  }

  // distribute the link data 
  yac_comm_alltoallv_callback(send_buffer, send_size_per_rank, COMM_PACKED,
                              temp_data->method_file->tags.link_data_alltoall_2,
                              comm, temp_data->method_file,
                              link_data_alltoall_2_callback, MSG_PRIO_HIGH);

  free(prefix_sum);
  free(send_size_per_rank);
  free(send_buffer);
  free(links);
  for (unsigned i = 0; i < temp_data->num_locations; ++i)
    free(temp_data->dist_src_indices[i].data);
  free(temp_data->dist_src_indices);
  free(temp_data);
}

static void
link_data_alltoall_1_callback(struct communicator * comm,
                              struct comm_message msg, void * user_data) {

  struct intermediate_method_file_data * temp_data = 
    (struct intermediate_method_file_data *)user_data;

  unsigned link_pack_size = yac_comm_pack_size(2, COMM_INT, comm) +
                            yac_comm_pack_size(1, COMM_UINT, comm) +
                            yac_comm_pack_size(1, COMM_DBLE, comm);

  unsigned num_links = msg.count / link_pack_size;

  temp_data->dist_link_data.links =
    malloc(num_links * sizeof(*temp_data->dist_link_data.links));

  int position, offset = 0;

  for (unsigned i = 0; i < num_links; ++i) {

    position = offset;

    yac_comm_unpack(msg.buffer, msg.count, &position,
                    &(temp_data->dist_link_data.links[i].src_idx), 1,
                    COMM_INT, comm);
    yac_comm_unpack(msg.buffer, msg.count, &position,
                    &(temp_data->dist_link_data.links[i].tgt_idx), 1,
                    COMM_INT, comm);
    yac_comm_unpack(msg.buffer, msg.count, &position,
                    &(temp_data->dist_link_data.links[i].points_idx), 1,
                    COMM_UINT, comm);
    yac_comm_unpack(msg.buffer, msg.count, &position,
                    &(temp_data->dist_link_data.links[i].weight), 1,
                    COMM_DBLE, comm);

    offset += link_pack_size;
  }

  temp_data->dist_link_data.count = num_links;

  // if the source indices have already been distributed
  for (unsigned i = 0; i < temp_data->num_locations; ++i)
    if (temp_data->dist_src_indices[i].count == (unsigned)-1) return;

  finalise_dist_link_data(temp_data);
}

static void
tgt_location_bcast_callback(struct communicator * comm, struct comm_message msg,
                            void * user_data) {

  struct interpolation_method_file * method_file =
    (struct interpolation_method_file *)user_data;

  method_file->dist_link_data.tgt_location =
    yac_get_location(*(int*)(msg.buffer));

  // if the links and target requests have already been distributed
  if ((method_file->dist_link_data.count != (unsigned)-1) &&
      (method_file->dist_tgt_indices.count != (unsigned)-1))
    process_tgt_requests(method_file);
}

static void
setup_dist_link_data(struct intermediate_method_file_data * temp_data,
                     char const * file_name) {

  struct communicator * comm = temp_data->comm;
  unsigned comm_size = yac_get_comm_size(comm);

  // read link data (each IO process has only a section of the global data)
  unsigned num_links;
  struct link_data * links;
  enum yac_location tgt_location;
  read_link_data(&links, &num_links, temp_data->method_file->src_locations,
                 &tgt_location, temp_data->method_file->num_pointsets,
                 yac_get_local_domain_name(temp_data->method_file->search),
                 yac_get_remote_domain_name(temp_data->method_file->search),
                 file_name, comm);

  // broadcast target point location from file
  int tmp_tgt_location = (int)tgt_location;
  unsigned root = 0;
  yac_comm_bcast_callback(&tmp_tgt_location, 1, COMM_INT, root,
                          temp_data->method_file->tags.tgt_location_bcast,
                          comm, temp_data->method_file,
                          tgt_location_bcast_callback, MSG_PRIO_HIGH);

  unsigned * ranks = malloc(num_links * sizeof(*ranks));
  unsigned * send_size_per_rank =
    calloc(comm_size, sizeof(*send_size_per_rank));

  unsigned link_pack_size = yac_comm_pack_size(2, COMM_INT, comm) +
                            yac_comm_pack_size(1, COMM_UINT, comm) +
                            yac_comm_pack_size(1, COMM_DBLE, comm);

  for (unsigned i = 0; i < num_links; ++i) {

    links[i].rank = compute_bucket(links[i].src_idx, comm_size);
    send_size_per_rank[links[i].rank] += link_pack_size;
  }

  // sort all links based on the rank
  qsort(links, num_links, sizeof(*links), compare_link_data_rank);

  unsigned send_buffer_size = link_pack_size * num_links;
  void * send_buffer = malloc(send_buffer_size);

  // pack links into the send buffer
  int position, offset = 0;
  for (unsigned i = 0; i < num_links; ++i) {

    position = offset;

    yac_comm_pack(&(links[i].src_idx), 1, COMM_INT, send_buffer,
                  send_buffer_size, &position, comm);
    yac_comm_pack(&(links[i].tgt_idx), 1, COMM_INT, send_buffer,
                  send_buffer_size, &position, comm);
    yac_comm_pack(&(links[i].points_idx), 1, COMM_UINT, send_buffer,
                  send_buffer_size, &position, comm);
    yac_comm_pack(&(links[i].weight), 1, COMM_DBLE, send_buffer,
                  send_buffer_size, &position, comm);

    offset += link_pack_size;
  }

  free(links);

  // distribute the link data 
  yac_comm_alltoallv_callback(send_buffer, send_size_per_rank, COMM_PACKED,
                              temp_data->method_file->tags.link_data_alltoall_1,
                              comm, temp_data, link_data_alltoall_1_callback,
                              MSG_PRIO_HIGH);

  free(send_buffer);
  free(send_size_per_rank);
  free(ranks);
}

static int compare_index_data_index (const void* a, const void* b) {
  
  if (((struct index_data*)a)->index != ((struct index_data*)b)->index)
    return (((struct index_data*)a)->index - ((struct index_data*)b)->index);
  else
    return ((((struct index_data*)b)->rank) - ((struct index_data*)a)->rank);
}

static void
src_indices_alltoall_callback(struct communicator * comm,
                              struct comm_message msg, void * user_data) {

  struct intermediate_method_file_data * temp_data =
    (struct intermediate_method_file_data *)user_data;

  enum yac_location location;

  if (temp_data->method_file->tags.src_indices_alltoall_cell == msg.tag)
    location = CELL;
  else if (temp_data->method_file->tags.src_indices_alltoall_corner == msg.tag)
    location = CORNER;
  else if (temp_data->method_file->tags.src_indices_alltoall_edge == msg.tag)
    location = EDGE;
  else
    yac_internal_abort_message("ERROR(src_indices_alltoall_callback): "
                               "invalid location", __FILE__, __LINE__);

  unsigned dist_src_indices_idx;

  for (dist_src_indices_idx = 0;
       dist_src_indices_idx < temp_data->num_locations; ++dist_src_indices_idx)
    if (temp_data->dist_src_indices[dist_src_indices_idx].location ==
        location) break;

  if (dist_src_indices_idx == temp_data->num_locations)
    yac_internal_abort_message(
      "ERROR(src_indices_alltoall_callback): location not found",
      __FILE__, __LINE__);

  unsigned num_src_indices = msg.count / 2;

  temp_data->dist_src_indices[dist_src_indices_idx].data =
    malloc(num_src_indices *
           sizeof(*(temp_data->dist_src_indices[dist_src_indices_idx].data)));

  int * recv_buffer = msg.buffer;

  for (unsigned i = 0; i < num_src_indices; ++i) {
    temp_data->dist_src_indices[dist_src_indices_idx].data[i].index =
      recv_buffer[2 * i + 0];
    temp_data->dist_src_indices[dist_src_indices_idx].data[i].rank =
      recv_buffer[2 * i + 1];
  }

  // sort source indices
  qsort(temp_data->dist_src_indices[dist_src_indices_idx].data, num_src_indices,
        sizeof(*temp_data->dist_src_indices[dist_src_indices_idx].data),
        compare_index_data_index);

  // this indicates that the source indices have been distributed
  temp_data->dist_src_indices[dist_src_indices_idx].count = num_src_indices;

  // if the links have already been distributed
  if (temp_data->dist_link_data.count == (unsigned)-1) return;
  for (unsigned i = 0; i < temp_data->num_locations; ++i)
    if (temp_data->dist_src_indices[i].count == (unsigned)-1) return;

  finalise_dist_link_data(temp_data);
}

static void
setup_dist_src_indices(struct intermediate_method_file_data * temp_data,
                       enum yac_location location) {

  struct communicator * comm = temp_data->comm;
  unsigned comm_rank = yac_get_comm_rank(comm);
  unsigned comm_size = yac_get_comm_size(comm);
  struct domain * domain = temp_data->method_file->domain;

  // distribute all non-halo global source indices among the source processes
  unsigned num_subdomains = yac_get_num_subdomains(domain);
  unsigned total_num_src_indices = 0;

  for (unsigned i = 0; i < num_subdomains; ++i)
    total_num_src_indices += yac_get_subdomain_data_size(domain, i, location) -
                             yac_get_num_total_halo_points(domain, i, location);

  int * src_indices = malloc(total_num_src_indices * sizeof(*src_indices));
  int * ranks = malloc(total_num_src_indices * sizeof(*ranks));
  unsigned * num_points_per_rank =
    calloc(comm_size, sizeof(*num_points_per_rank));

  // gather source indices
  for (unsigned i = 0, offset = 0; i < num_subdomains; ++i) {

    yac_get_non_halo_points(domain, i, location, src_indices + offset);
    offset += yac_get_subdomain_data_size(domain, i, location) -
              yac_get_num_total_halo_points(domain, i, location);
  }

  for (unsigned i = 0; i < total_num_src_indices; ++i) {

    ranks[i] = compute_bucket(src_indices[i], comm_size);
    num_points_per_rank[ranks[i]] += 2;
  }

  // sort source indices based on the ranks they are assigned to
  yac_quicksort_index(ranks, total_num_src_indices, src_indices);

  int * send_buffer = malloc(2 * total_num_src_indices * sizeof(*send_buffer));

  for (unsigned i = 0; i < total_num_src_indices; ++i) {
    send_buffer[2 * i + 0] = src_indices[i];
    send_buffer[2 * i + 1] = comm_rank;
  }

  free(ranks);
  free(src_indices);

  unsigned tag;

  switch (location) {
    case (CELL):
      tag = temp_data->method_file->tags.src_indices_alltoall_cell;
      break;
    case (CORNER):
      tag = temp_data->method_file->tags.src_indices_alltoall_corner;
      break;
    case (EDGE):
      tag = temp_data->method_file->tags.src_indices_alltoall_edge;
      break;
    default:
      yac_internal_abort_message(
        "ERROR(setup_dist_src_indices): invalid location", __FILE__, __LINE__);
  };

  // distribute source indices among all processes
  yac_comm_alltoallv_callback(send_buffer, num_points_per_rank, COMM_INT,
                              tag, comm, temp_data,
                              src_indices_alltoall_callback, MSG_PRIO_HIGH);

  free(send_buffer);
  free(num_points_per_rank);
}

/**
 * constructor for interpolation method file
 */
struct interpolation_method *
yac_new_interpolation_method_file(struct global_search * search,
                                  struct domain * domain,
                                  char const * stack_name,
                                  enum yac_location * src_locations,
                                  unsigned num_pointsets,
                                  char const * file_name) {

  struct interpolation_method_file * method_file =
    malloc(1 * sizeof(*method_file));

  method_file->vtable = &interpolation_method_file_vtable;
  method_file->finish_callback = NULL;
  method_file->finish_user_data = NULL;
  method_file->search = search;
  method_file->domain = domain;
  method_file->src_locations = malloc(num_pointsets * sizeof(*(src_locations)));
  memcpy(method_file->src_locations, src_locations,
         num_pointsets * sizeof(*(src_locations)));
  method_file->num_pointsets = num_pointsets;
  method_file->dist_tgt_indices.count = (unsigned)-1;
  method_file->dist_tgt_indices.location = LOC_INVALID;
  method_file->dist_link_data.count = (unsigned)-1;
  method_file->dist_link_data.tgt_location = LOC_INVALID;

  yac_init_interpolation_method((struct interpolation_method *)method_file,
                                search);

  generate_interpolation_method_file_tag(method_file, stack_name, file_name,
                                         &(method_file->tags));

  struct intermediate_method_file_data * temp_data =
    malloc(1 * sizeof(*temp_data));

  temp_data->method_file = method_file;
  temp_data->comm = yac_get_domain_comm(method_file->domain);
  temp_data->dist_link_data.count = (unsigned)-1;

  {
    unsigned cell_flag = 0, corner_flag = 0, edge_flag = 0;
    for (unsigned i = 0; i < num_pointsets; ++i) {
      switch (src_locations[i]) {
        case (CELL):   cell_flag = 1;   break;
        case (CORNER): corner_flag = 1; break;
        case (EDGE):   edge_flag = 1;   break;
      };
    }
    temp_data->num_locations = cell_flag + corner_flag + edge_flag;
    temp_data->dist_src_indices =
      malloc(temp_data->num_locations * sizeof(*(temp_data->dist_src_indices)));
    if (cell_flag)
      temp_data->dist_src_indices[0].location = CELL;
    if (corner_flag)
      temp_data->dist_src_indices[cell_flag].location = CORNER;
    if (edge_flag)
      temp_data->dist_src_indices[cell_flag+corner_flag].location = CORNER;
  }

  // set up a distributed directory for all global indices and their owners in
  // the source domain
  for (unsigned i = 0; i < temp_data->num_locations; ++i)
    temp_data->dist_src_indices[i].count = (unsigned)-1;
  for (unsigned i = 0; i < temp_data->num_locations; ++i)
    setup_dist_src_indices(temp_data, src_locations[i]);

  // set up a distributed directory for all links from the weight files
  setup_dist_link_data(temp_data, file_name);

  return (struct interpolation_method *)method_file;
}

static void
tgt_indices_alltoall_callback(struct communicator * comm,
                              struct comm_message msg, void * user_data) {

  struct interpolation_method_file * method_file =
    (struct interpolation_method_file *)user_data;

  unsigned num_tgt_indices = msg.count / 2;

  method_file->dist_tgt_indices.data =
    malloc(num_tgt_indices *
           sizeof(*(method_file->dist_tgt_indices.data)));

  int * recv_buffer = msg.buffer;

  for (unsigned i = 0; i < num_tgt_indices; ++i) {
    method_file->dist_tgt_indices.data[i].index = recv_buffer[2 * i + 0];
    method_file->dist_tgt_indices.data[i].rank = recv_buffer[2 * i + 1];
  }

  // sort source indices
  qsort(method_file->dist_tgt_indices.data, num_tgt_indices,
        sizeof(*method_file->dist_tgt_indices.data), compare_index_data_index);

  // this indicates that the source indices have been distributed
  method_file->dist_tgt_indices.count = num_tgt_indices;

  // if the links and the target location(from file) have already been
  // distributed
  if ((method_file->dist_link_data.count != (unsigned)-1) &&
      (method_file->dist_link_data.tgt_location != LOC_INVALID))
    process_tgt_requests(method_file);
}

static int compare_tgt_reorder_data(const void * a, const void * b) {

  if (((struct tgt_reorder_data*)a)->rank !=
      ((struct tgt_reorder_data*)b)->rank)
    return (((struct tgt_reorder_data*)a)->rank -
            ((struct tgt_reorder_data*)b)->rank);
  else
    return (((struct tgt_reorder_data*)a)->index -
            ((struct tgt_reorder_data*)b)->index);
}

static void
distribute_tgt_indices(struct interpolation_method_file * method_file,
                       unsigned num_global_tgt_ids) {

  struct communicator * comm = yac_get_domain_comm(method_file->domain);
  unsigned comm_rank = yac_get_comm_rank(comm);
  unsigned comm_size = yac_get_comm_size(comm);

  struct tgt_reorder_data * tgt_data =
    malloc(num_global_tgt_ids * sizeof(*tgt_data));
  unsigned * num_points_per_rank =
    calloc(comm_size, sizeof(*num_points_per_rank));

  unsigned have_coordinates = (method_file->x_coordinates != NULL) &&
                              (method_file->y_coordinates != NULL);

  for (unsigned i = 0; i < num_global_tgt_ids; ++i) {

    tgt_data[i].rank =
      compute_bucket(method_file->global_tgt_ids[i], comm_size);
    tgt_data[i].index = method_file->global_tgt_ids[i];
    if (have_coordinates) {
      tgt_data[i].x = method_file->x_coordinates[i];
      tgt_data[i].y = method_file->y_coordinates[i];
    }
    num_points_per_rank[tgt_data[i].rank] += 2;
  }

  // sort the target data first based on rank and second on index
  qsort(tgt_data, num_global_tgt_ids, sizeof(*tgt_data),
        compare_tgt_reorder_data);

  int * send_buffer = malloc(2 * num_global_tgt_ids * sizeof(*send_buffer));

  for (unsigned i = 0; i < num_global_tgt_ids; ++i) {

    method_file->global_tgt_ids[i] = tgt_data[i].index;
    if (have_coordinates) {
      method_file->x_coordinates[i] = tgt_data[i].x;
      method_file->y_coordinates[i] = tgt_data[i].y;
    }
    send_buffer[2 * i + 0] = tgt_data[i].index;
    send_buffer[2 * i + 1] = comm_rank;
  }

  free(tgt_data);

  // distribute source indices among all processes
  yac_comm_alltoallv_callback(send_buffer, num_points_per_rank, COMM_INT,
                              method_file->tags.tgt_indices_alltoall,
                              comm, method_file, tgt_indices_alltoall_callback,
                              MSG_PRIO_HIGH);

  free(send_buffer);
  free(num_points_per_rank);
}

static void
do_search_interpolation_method_file(struct interpolation_method ** method,
                                    struct interpolation_plan_element ** plan_stack,
                                    int * global_ids, double * x_coordinates,
                                    double * y_coordinates,
                                    enum yac_location tgt_location,
                                    unsigned num_points,
                                    unsigned * num_interpolated_points,
                                    struct interpolation_method_data_request ** data_request) {

  struct interpolation_method_file * method_file =
    (struct interpolation_method_file*)(method[0]);

  method_file->method_stack = method;
  method_file->plan_stack = plan_stack;
  method_file->global_tgt_ids = global_ids;
  method_file->x_coordinates = x_coordinates;
  method_file->y_coordinates = y_coordinates;
  method_file->num_global_tgt_ids = num_points;
  method_file->num_interpolated_points = num_interpolated_points;
  method_file->data_request = data_request;
  method_file->dist_tgt_indices.location = tgt_location;

  //---------------------------------------------------------------------------
  // lookup target points in distributed link data and initiate lookup of links
  //---------------------------------------------------------------------------
  distribute_tgt_indices(method_file, num_points);
}

static void
enddef_interpolation_method_file(struct interpolation_method ** method) {

  struct interpolation_method_file * method_file =
    (struct interpolation_method_file*)(method[0]);
  struct communicator * comm = yac_get_domain_comm(method_file->domain);

  while(yac_comm_wait(comm, method_file->tags.tgt_indices_alltoall) ||
        yac_comm_wait(comm, method_file->tags.src_indices_alltoall_cell) ||
        yac_comm_wait(comm, method_file->tags.src_indices_alltoall_corner) ||
        yac_comm_wait(comm, method_file->tags.src_indices_alltoall_edge) ||
        yac_comm_wait(comm, method_file->tags.link_data_alltoall_1) ||
        yac_comm_wait(comm, method_file->tags.link_data_alltoall_2) ||
        yac_comm_wait(comm, method_file->tags.results_alltoall));

  if (method[1] != NULL)
    method[1]->vtable->enddef(method + 1);
}

static void
get_source_exchange_data_interpolation_method_file(
   struct interpolation_method ** method,
   struct interpolation_method_data_request *** data_request) {

   struct interpolation_method_file * method_file;

   method_file = (struct interpolation_method_file*)(method[0]);

   *data_request = method_file->data_request;
   method_file->data_request = NULL;
}

static
void delete_interpolation_method_file(struct interpolation_method * method) {

  struct interpolation_method_file * method_file =
    (struct interpolation_method_file*)method;

  free(method_file->src_locations);
  free(method);
}

static struct global_search *
get_global_search(struct interpolation_method * method) {

  return ((struct interpolation_method_file*)(method))->search;
}

static void
set_finish_callback(struct interpolation_method * method,
                    void (*callback)(void * user_data),
                    void * user_data) {

  struct interpolation_method_file * method_file;

  method_file = (struct interpolation_method_file*)method;

  method_file->finish_callback = callback;
  method_file->finish_user_data = user_data;
}
