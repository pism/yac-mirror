/**
 * @file test_field_interpolation_parallel6.c
 *
 * @copyright Copyright  (C)  2013 DKRZ, MPI-M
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
#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#ifdef HAVE_C_NETCDF
#include <netcdf.h>
#endif

#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <unistd.h>

#ifdef USE_MPI
#include <mpi.h>
#endif

#include "tests.h"

#include "grid.h"
#include "grid_reg2d.h"
#include "communicator.h"
#include "communicator_mpi.h"
#include "domain.h"
#include "global_search.h"
#include "interpolation_method_file.h"
#include "interpolation_method_avg.h"
#include "fields.h"
#include "field_interpolation_gen.h"
#include "field_interpolation_gen_src.h"
#include "field_interpolation_gen_tgt.h"

// needs to be a multiple of 2
#define NUM_CELLS_X 128
#define NUM_CELLS_Y 128
#define NUM_CELLS_X_2 64
#define NUM_CELLS_Y_2 64

#if defined HAVE_C_NETCDF && defined USE_MPI
static void
write_weight_file(char const * file_name, int * src_address, int * tgt_address,
                  double * weights, unsigned num_links, unsigned num_src_fields,
                  unsigned * num_links_per_src_field);

static void
check_weight_file(char const * file_name, int * ref_src_address,
                  int * ref_tgt_address, double * ref_weights,
                  unsigned ref_num_links, unsigned ref_num_src_fields,
                  unsigned * ref_num_links_per_src_field);

static void generate_input_weights();

static void generate_ref_weights();

void submain_src(struct communicator * global_comm,
                 struct communicator * domain_comm);

void submain_tgt(struct communicator * global_comm,
                 struct communicator * domain_comm);

// link data for input weight file
unsigned num_links_file = 4*NUM_CELLS_X_2*NUM_CELLS_Y_2;
int src_address_file[NUM_CELLS_Y_2][NUM_CELLS_X_2][4];
int tgt_address_file[NUM_CELLS_Y_2][NUM_CELLS_X_2][4];
double weights_file[NUM_CELLS_Y_2][NUM_CELLS_X_2][4];

// reference link data for output weight file
unsigned ref_num_links = 4*NUM_CELLS_X*NUM_CELLS_Y;

int ref_src_address[NUM_CELLS_Y][NUM_CELLS_X][4];
int ref_tgt_address[NUM_CELLS_Y][NUM_CELLS_X][4];
double ref_weights[NUM_CELLS_Y][NUM_CELLS_X][4];

// grid information (is the same for source and target)
unsigned cyclic[2] = {0,0};
double global_coordinates_x[NUM_CELLS_X + 1];
double global_coordinates_y[NUM_CELLS_X + 1];

int main (void) {

  generate_input_weights();
  generate_ref_weights();

  for (unsigned i = 0; i < NUM_CELLS_X + 1; ++i)
    global_coordinates_x[i] = (double)i * rad;

  for (unsigned i = 0; i < NUM_CELLS_Y + 1; ++i)
    global_coordinates_y[i] = (double)i * rad;

  struct communicator * global_comm;

  global_comm = yac_mpi_comm_new();

  if (yac_get_comm_size(global_comm) == 5) {

    int my_global_rank;

    my_global_rank = yac_get_comm_rank(global_comm);

    struct communicator * comm;

    comm = yac_comm_split(global_comm, my_global_rank < 4, 0);

    if (my_global_rank < 4)
      submain_src(global_comm, comm);
    else
      submain_tgt(global_comm, comm);

    yac_free_communicator(comm);
  } else
    PUT_ERR("invalid number of processes\n");

  yac_free_communicator(global_comm);

  MPI_Finalize();

  return TEST_EXIT_CODE;
}

void submain_tgt(struct communicator * global_comm,
                 struct communicator * domain_comm) {

   struct grid * grid;
   unsigned num_cells[2] = {NUM_CELLS_X, NUM_CELLS_Y};

   grid = yac_reg2d_grid_new(global_coordinates_x, global_coordinates_y,
                             num_cells, cyclic);

   struct subdomain subdomain;
   int global_corner_ids[NUM_CELLS_X+1][NUM_CELLS_Y+1];
   unsigned corner_is_on_rank[NUM_CELLS_X+1][NUM_CELLS_Y+1];
   int global_cell_ids[NUM_CELLS_X][NUM_CELLS_Y];
   unsigned cell_is_on_rank[NUM_CELLS_X][NUM_CELLS_Y];

   for (unsigned i = 0, id = 0; i < NUM_CELLS_Y + 1; ++i) {
     for (unsigned j = 0; j < NUM_CELLS_X + 1; ++j, ++id) {
       global_corner_ids[i][j] = id;
       corner_is_on_rank[i][j] = -1;
     }
   }

   for (unsigned i = 0, id = 0; i < NUM_CELLS_Y; ++i) {
     for (unsigned j = 0; j < NUM_CELLS_X; ++j, ++id) {
       global_cell_ids[i][j] = id;
       cell_is_on_rank[i][j] = -1;
     }
   }

   yac_init_subdomain_unstruct(&subdomain, grid, domain_comm,
                               &global_corner_ids[0][0], &corner_is_on_rank[0][0],
                               &global_cell_ids[0][0], &cell_is_on_rank[0][0], NULL, NULL);

   struct domain domain;
   struct subdomain * subdomains = &subdomain;

   yac_init_domain(&domain, domain_comm, &subdomains, 1, "domain 2");
   yac_enddef_domain(&domain);

   struct global_search * search;

   search = yac_global_search_new(&domain, "domain 1", global_comm, 1, 1);
   yac_enddef_global_search(search);


   double cell_coordinates_x[NUM_CELLS_X];
   double cell_coordinates_y[NUM_CELLS_Y];

   for (unsigned i = 0; i < NUM_CELLS_X; ++i)
     cell_coordinates_x[i] = ((double)i + 0.5)*rad;
   for (unsigned i = 0; i < NUM_CELLS_Y; ++i)
     cell_coordinates_y[i] = ((double)i + 0.5)*rad;

   struct points points_cells;

   yac_init_points(&points_cells, grid, CELL, cell_coordinates_x, cell_coordinates_y);

   struct coupling_field * field;
   struct points * points_per_subdomain = &points_cells;

   struct points ** points_set = &points_per_subdomain;

   field = yac_coupling_field_new("field 2", 0, &domain, &points_set, NULL, 1);

   { // test interpolation

      //---------------------------
      // set up field interpolation
      //---------------------------

      struct field_interpolation_gen * interpolation_gen;

      interpolation_gen =
        yac_new_field_interpolation_gen_tgt_mask(&points_set, NULL, 1, "field 2",
                                                 search, "field 1", 0,
                                                 TGT_NO_INTERP);

      yac_enddef_field_interpolation_gen(interpolation_gen);

      struct field_interpolation * interpolation;

      interpolation = yac_get_field_interpolation(interpolation_gen, "field 2",
                                                  "field 1");

      //---------------------
      // do the interpolation
      //---------------------

      double target_field[NUM_CELLS_X][NUM_CELLS_Y];
      double * target_field_ = &target_field[0][0];
      double ** target_data = &target_field_;

      for (unsigned i = 0; i < NUM_CELLS_Y; ++i)
        for (unsigned j = 0; j < NUM_CELLS_X; ++j)
          target_field[i][j] = -1;

      yac_get_field(interpolation, &target_data, 1);

      //---------------------------
      // check interpolation result
      //---------------------------

      // ensure that the weight file has been written
      MPI_Barrier(MPI_COMM_WORLD);

      // double ref_target_field[2][6];

      // for (unsigned i = 0; i < 2; ++i) {
        // for (unsigned j = 0; j < 6; ++j) {

          // if (cell_is_on_rank[my_rank][i][j] == -1) {

            // ref_target_field[i][j] = 0;

            // for (unsigned k = 0; k < 4; ++k)
              // ref_target_field[i][j] +=
                // ref_weights[4 * global_cell_ids[my_rank][i][j] + k] *
                // (double)ref_src_address[4 * global_cell_ids[my_rank][i][j] + k];

          // } else {
            // ref_target_field[i][j] = -1;
          // }
        // }
      // }

      // for (unsigned i = 0; i < 2; ++i)
        // for (unsigned j = 0; j < 6; ++j)
          // if (target_field[i][j] != ref_target_field[i][j])
            // PUT_ERR("wrong interpolation result\n")

      //--------
      // cleanup
      //--------

      yac_delete_field_interpolation_gen(interpolation_gen);
      yac_delete_field_interpolation(interpolation);

      yac_reset_interpolation_method();
   }

   //--------
   // cleanup
   //--------

   yac_coupling_field_delete(field);
   yac_global_search_delete(search);
   yac_free_domain(&domain);
   yac_free_points(&points_cells);
   yac_delete_grid(grid);
}

void submain_src(struct communicator * global_comm,
                 struct communicator * domain_comm) {

   char const filename_in[] = "weight_file_in.nc";
   char const filename_out[] = "weight_file_out.nc";

   int my_rank;

   my_rank = yac_get_comm_rank(domain_comm);

    // create a weight file
   if (my_rank == 0)
     write_weight_file(filename_in, &src_address_file[0][0][0],
                       &tgt_address_file[0][0][0], &weights_file[0][0][0],
                       num_links_file, 1, &num_links_file);

   struct grid * grid;
   unsigned num_cells[2] = {NUM_CELLS_X_2+1,NUM_CELLS_Y_2+1};

   int x_offset, y_offset;

   switch (my_rank) {
     default:
     case(0):
       x_offset = 0;
       y_offset = 0;
       break;
     case(1):
       x_offset = NUM_CELLS_X_2 - 1;
       y_offset = 0;
       break;
     case(2):
       x_offset = NUM_CELLS_X_2 - 1;
       y_offset = NUM_CELLS_Y_2 - 1;
       break;
     case(3):
       x_offset = 0;
       y_offset = NUM_CELLS_Y_2 - 1;
       break;
   };

   grid = yac_reg2d_grid_new(global_coordinates_x + x_offset,
                             global_coordinates_y + y_offset, num_cells, cyclic);

   struct subdomain subdomain;

   int global_corner_ids[NUM_CELLS_Y_2+1+1][NUM_CELLS_X_2+1+1];
   unsigned corner_is_on_rank[NUM_CELLS_Y_2+1+1][NUM_CELLS_X_2+1+1];
   int global_cell_ids[NUM_CELLS_Y_2+1][NUM_CELLS_X_2+1];
   unsigned cell_is_on_rank[NUM_CELLS_Y_2+1][NUM_CELLS_X_2+1];

   for (unsigned i = 0; i < NUM_CELLS_Y_2+1+1; ++i)
     for (unsigned j = 0; j < NUM_CELLS_X_2+1+1; ++j)
       global_corner_ids[i][j] =
         (i + y_offset) * (NUM_CELLS_Y + 1) + (j + x_offset);

   for (unsigned i = 0; i < NUM_CELLS_Y_2+1; ++i)
     for (unsigned j = 0; j < NUM_CELLS_X_2+1; ++j)
       global_cell_ids[i][j] = (i + y_offset) * (NUM_CELLS_Y) +
                               (j + x_offset);

   for (unsigned i = 0; i < NUM_CELLS_Y_2+1+1; ++i)
     for (unsigned j = 0; j < NUM_CELLS_X_2+1+1; ++j)
       corner_is_on_rank[i][j] = -1;
   for (unsigned i = 0; i < NUM_CELLS_Y_2+1; ++i)
     for (unsigned j = 0; j < NUM_CELLS_X_2+1; ++j)
       cell_is_on_rank[i][j] = -1;

   // middle point
   switch (my_rank) {
     default:
     case(0):
       corner_is_on_rank[NUM_CELLS_Y_2+1][NUM_CELLS_X_2+1] = 2;
       cell_is_on_rank[NUM_CELLS_Y_2][NUM_CELLS_X_2] = 2;
       break;
     case(1):
       corner_is_on_rank[NUM_CELLS_Y_2+1][0] = 3;
       cell_is_on_rank[NUM_CELLS_Y_2][0] = 3;
       break;
     case(2):
       corner_is_on_rank[0][0] = 0;
       cell_is_on_rank[0][0] = 0;
       break;
     case(3):
       corner_is_on_rank[0][NUM_CELLS_X_2+1] = 1;
       cell_is_on_rank[0][NUM_CELLS_X_2] = 1;
       break;
   };

   // halo edges
   for (unsigned i = 0; i < NUM_CELLS_X_2+1; ++i) {
     switch(my_rank) {
       default:
       case(0):
         corner_is_on_rank[NUM_CELLS_Y_2+1][i] = 3;
         break;
       case(1):
         corner_is_on_rank[NUM_CELLS_Y_2+1][i+1] = 2;
         break;
       case(2):
         corner_is_on_rank[0][i+1] = 1;
         break;
       case(3):
         corner_is_on_rank[0][i] = 0;
         break;
     };
   }
   for (unsigned i = 0; i < NUM_CELLS_Y_2+1; ++i) {
     switch(my_rank) {
       default:
       case(0):
         corner_is_on_rank[i][NUM_CELLS_X_2+1] = 1;
         break;
       case(1):
         corner_is_on_rank[i][0] = 0;
         break;
       case(2):
         corner_is_on_rank[i+1][0] = 3;
         break;
       case(3):
         corner_is_on_rank[i+1][NUM_CELLS_X_2+1] = 2;
         break;
     };
   }

   // halo edges
   for (unsigned i = 0; i < NUM_CELLS_X_2; ++i) {
     switch(my_rank) {
       default:
       case(0):
         cell_is_on_rank[NUM_CELLS_Y_2][i] = 3;
         break;
       case(1):
         cell_is_on_rank[NUM_CELLS_Y_2][i+1] = 2;
         break;
       case(2):
         cell_is_on_rank[0][i+1] = 1;
         break;
       case(3):
         cell_is_on_rank[0][i] = 0;
         break;
     };
   }
   for (unsigned i = 0; i < NUM_CELLS_Y_2; ++i) {
     switch(my_rank) {
       default:
       case(0):
         cell_is_on_rank[i][NUM_CELLS_X_2] = 1;
         break;
       case(1):
         cell_is_on_rank[i][0] = 0;
         break;
       case(2):
         cell_is_on_rank[i+1][0] = 3;
         break;
       case(3):
         cell_is_on_rank[i+1][NUM_CELLS_X_2] = 2;
         break;
     };
   }

   yac_init_subdomain_unstruct(&subdomain, grid, domain_comm,
                               &global_corner_ids[0][0], &corner_is_on_rank[0][0],
                               &global_cell_ids[0][0], &cell_is_on_rank[0][0], NULL, NULL);

   struct domain domain;
   struct subdomain * subdomains[1] = {&subdomain};

   yac_init_domain(&domain, domain_comm, subdomains, 1, "domain 1");
   yac_enddef_domain(&domain);

   struct global_search * search;

   search = yac_global_search_new(&domain, "domain 2", global_comm, 1, 1);
   yac_enddef_global_search(search);

   struct points points_corner;

   yac_init_points(&points_corner, grid, CORNER,
                   global_coordinates_x + x_offset,
                   global_coordinates_y + y_offset);

   struct coupling_field * field;
   struct points * points_per_subdomain = &points_corner;
   struct points ** points_set = &points_per_subdomain;

   field = yac_coupling_field_new("field 1", 0, &domain, &points_set, NULL, 1);

   { // test interpolation using weights from file and avg

      struct interpolation_method * method_file, * method_avg;

      enum yac_location locations[1] = {CORNER};

      method_file =
        yac_new_interpolation_method_file(search, &domain, "file/avg stack",
                                          locations, 1, "weight_file_in.nc");
      method_avg =
        yac_new_interpolation_method_avg_mask(search, &domain, "file/avg stack",
                                              &points_set, NULL, 1, 0, 0, 0, 0);

      //---------------------------
      // set up field interpolation
      //---------------------------

      struct field_interpolation_gen * interpolation_gen;
      struct interpolation_method * interpolation_method_stack[] = {method_file,
                                                                    method_avg,
                                                                    NULL};

      interpolation_gen =
        yac_new_field_interpolation_gen_src(&points_set, 1, "field 1", search,
                                            "field 2", interpolation_method_stack,
                                            filename_out);

      yac_enddef_field_interpolation_gen(interpolation_gen);

      struct field_interpolation * interpolation;

      interpolation = yac_get_field_interpolation(interpolation_gen, "field 1",
                                                  "field 2");

      //---------------------
      // do the interpolation
      //---------------------

      double source_field_point_data[NUM_CELLS_Y_2+1+1][NUM_CELLS_X_2+1+1];

      for (unsigned i = 0; i < NUM_CELLS_Y_2+1+1; ++i)
        for (unsigned j = 0; j < NUM_CELLS_X_2+1+1; ++j)
          source_field_point_data[i][j] =
            (corner_is_on_rank[i][j] == -1)?((double)global_corner_ids[i][j]):
                                            ((double)-1);

      double * source_field_subdomain_data = &source_field_point_data[0][0];
      double ** source_field_subdomain_data_ = &source_field_subdomain_data;
      double *** source_data = &source_field_subdomain_data_;

      yac_put_field(interpolation, &source_data, 1);

      //------------------------------
      // check the written weight file
      //------------------------------

      // ensure that the weight file has been written
      MPI_Barrier(MPI_COMM_WORLD);

      if (my_rank == 0)
        check_weight_file(filename_out, &ref_src_address[0][0][0],
                          &ref_tgt_address[0][0][0], &ref_weights[0][0][0],
                          ref_num_links, 1, &ref_num_links);

      //---------
      // clean up
      //---------

      yac_delete_field_interpolation_gen(interpolation_gen);
      yac_delete_field_interpolation(interpolation);
      yac_delete_interpolation_method(method_avg);
      yac_delete_interpolation_method(method_file);

      yac_reset_interpolation_method();
   }

   //---------
   // clean up
   //---------

   yac_coupling_field_delete(field);
   yac_global_search_delete(search);
   yac_free_domain(&domain);
   yac_free_points(&points_corner);
   yac_delete_grid(grid);

   // delete weight file
   if (my_rank == 0) {
     // unlink(filename_in);
     // unlink(filename_out);
   }
}

static void handle_error(int status) {
  const char *err_string;
  err_string = nc_strerror(status);
  printf ("%s \n", err_string);
  if (status != NC_NOERR) {
    exit(EXIT_FAILURE);
  }
}

static void
write_weight_file(char const * file_name, int * src_id, int * tgt_id,
                  double * weights, unsigned num_links, unsigned num_src_fields,
                  unsigned * num_links_per_src_field) {

  int ncid, status;

  // create file
  status = nc_create(file_name, NC_CLOBBER, &ncid);
  if (status != NC_NOERR) handle_error(status);

  int dim_weight_id[3];

  // define map size dimensions
  status = nc_def_dim(ncid, "num_links", num_links, &dim_weight_id[0]);
  if (status != NC_NOERR) handle_error(status);
  status = nc_def_dim(ncid, "num_wgts", 1, &dim_weight_id[1]);
  if (status != NC_NOERR) handle_error(status);
  status = nc_def_dim(ncid, "num_src_fields", num_src_fields, &dim_weight_id[2]);
  if (status != NC_NOERR) handle_error(status);

  int var_src_add_id, var_dst_add_id, var_weight_id, var_num_links_id;

  // define mapping array
  status = nc_def_var(ncid, "src_address", NC_INT, 1, dim_weight_id, &var_src_add_id);
  if (status != NC_NOERR) handle_error(status);
  status = nc_def_var(ncid, "dst_address", NC_INT, 1, dim_weight_id, &var_dst_add_id);
  if (status != NC_NOERR) handle_error(status);
  status = nc_def_var(ncid, "remap_matrix", NC_DOUBLE, 2, dim_weight_id, &var_weight_id);
  if (status != NC_NOERR) handle_error(status);
  status = nc_def_var(ncid, "num_links_per_src_field", NC_INT, 1, dim_weight_id + 2, &var_num_links_id);
  if (status != NC_NOERR) handle_error(status);

  // end definition
  status = nc_enddef(ncid);
  if (status != NC_NOERR) handle_error(status);

  // write mapping data

  int * src_address = malloc(num_links * sizeof(*src_address));
  int * tgt_address = malloc(num_links * sizeof(*tgt_address));

  for (unsigned i = 0; i < num_links; i++) {
    src_address[i] = src_id[i] + 1;
    tgt_address[i] = tgt_id[i] + 1;
  }

  status = nc_put_var_int(ncid, var_src_add_id, src_address);
  if (status != NC_NOERR) handle_error(status);
  status = nc_put_var_int(ncid, var_dst_add_id, tgt_address);
  if (status != NC_NOERR) handle_error(status);

  free(src_address);
  free(tgt_address);

  status = nc_put_var_double(ncid, var_weight_id, weights);
  if (status != NC_NOERR) handle_error(status);

  status = nc_put_var_int(ncid, var_num_links_id, num_links_per_src_field);
  if (status != NC_NOERR) handle_error(status);

  status = nc_close(ncid);
  if (status != NC_NOERR) handle_error(status);
}

static void
check_weight_file(char const * file_name, int * ref_src_address,
                  int * ref_tgt_address, double * ref_weights,
                  unsigned ref_num_links, unsigned ref_num_src_fields,
                  unsigned * ref_num_links_per_src_field) {

  int ncid, status;

  // open file
  status = nc_open(file_name, NC_NOWRITE, &ncid);
  if (status != NC_NOERR) handle_error(status);

  int dimid;
  size_t dimlen;
  status = nc_inq_dimid(ncid, "num_wgts", &dimid);
  if (status != NC_NOERR) handle_error(status);
  status = nc_inq_dimlen(ncid, dimid, &dimlen);
  if (status != NC_NOERR) handle_error(status);
  if (dimlen != 1)
      yac_internal_abort_message("ERROR(check_weight_file): test only supports "
                                 "num_wgts == 1", __FILE__, __LINE__);

  // get number of links from file
  size_t num_links;
  status = nc_inq_dimid(ncid, "num_links", &dimid);
  if (status != NC_NOERR) handle_error(status);
  status = nc_inq_dimlen(ncid, dimid, &num_links);
  if (status != NC_NOERR) handle_error(status);
  if (num_links == 0)
      yac_internal_abort_message("ERROR(check_weight_file): no links defined",
                                 __FILE__, __LINE__);
  if (ref_num_links != num_links)
    PUT_ERR("wrong number of links in weight file\n");

  // get number of links from file
  size_t num_src_fields;
  status = nc_inq_dimid(ncid, "num_src_fields", &dimid);
  if (status != NC_NOERR) handle_error(status);
  status = nc_inq_dimlen(ncid, dimid, &num_src_fields);
  if (status != NC_NOERR) handle_error(status);
  if (num_src_fields == 0)
      yac_internal_abort_message("ERROR(check_weight_file): no source fields",
                                 __FILE__, __LINE__);
  if (ref_num_src_fields != num_src_fields)
    PUT_ERR("wrong number of source fields in weight file\n");

  int * src_address = malloc(num_links * sizeof(*src_address));
  int * tgt_address = malloc(num_links * sizeof(*tgt_address));
  double * weights = malloc(num_links * sizeof(*weights));
  int * num_links_per_src_field =
    malloc(num_src_fields * sizeof(*num_links_per_src_field));

  // read data
  int var_id;
  status = nc_inq_varid(ncid, "src_address", &var_id);
  if (status != NC_NOERR) handle_error(status);
  status = nc_get_var_int(ncid, var_id, src_address);
  if (status != NC_NOERR) handle_error(status);

  status = nc_inq_varid(ncid, "dst_address", &var_id);
  if (status != NC_NOERR) handle_error(status);
  status = nc_get_var_int(ncid, var_id, tgt_address);
  if (status != NC_NOERR) handle_error(status);

  status = nc_inq_varid(ncid, "remap_matrix", &var_id);
  if (status != NC_NOERR) handle_error(status);
  status = nc_get_var_double(ncid, var_id, weights);
  if (status != NC_NOERR) handle_error(status);

  status = nc_inq_varid(ncid, "num_links_per_src_field", &var_id);
  if (status != NC_NOERR) handle_error(status);
  status = nc_get_var_int(ncid, var_id, num_links_per_src_field);
  if (status != NC_NOERR) handle_error(status);

  // check data
  for (unsigned i = 0; i < num_links; ++i)
    if (ref_src_address[i] != src_address[i] - 1)
      PUT_ERR("wrong src_address\n");
  for (unsigned i = 0; i < num_links; ++i)
    if (ref_tgt_address[i] != tgt_address[i] - 1)
      PUT_ERR("wrong tgt_address\n");
  for (unsigned i = 0; i < num_links; ++i)
    if (fabs(ref_weights[i] - weights[i]) > 1e-10)
      PUT_ERR("wrong weight\n");
  for (unsigned i = 0; i < num_src_fields; ++i)
    if (ref_num_links_per_src_field[i] != num_links_per_src_field[i])
      PUT_ERR("wrong number of links per source field\n");

  // clean up
  free(src_address);
  free(tgt_address);
  free(weights);
  free(num_links_per_src_field);

  // close file
  status = nc_close(ncid);
  if (status != NC_NOERR) handle_error(status);
}

static void
generate_input_weights() {

  for (unsigned i = 0; i < NUM_CELLS_Y_2; ++i) {
    for (unsigned j = 0; j < NUM_CELLS_X_2; ++j) {
      src_address_file[i][j][0] =
        0 + (i + NUM_CELLS_Y_2 / 2) * (NUM_CELLS_X + 1) + (j + NUM_CELLS_X_2 / 2);
      src_address_file[i][j][1] =
        1 + (i + NUM_CELLS_Y_2 / 2) * (NUM_CELLS_X + 1) + (j + NUM_CELLS_X_2 / 2);
      src_address_file[i][j][2] =
        0 + (i + 1 + NUM_CELLS_Y_2 / 2) * (NUM_CELLS_X + 1) + (j + NUM_CELLS_X_2 / 2);
      src_address_file[i][j][3] =
        1 + (i + 1 + NUM_CELLS_Y_2 / 2) * (NUM_CELLS_X + 1) + (j + NUM_CELLS_X_2 / 2);
      for (unsigned k = 0; k < 4; ++k)
        tgt_address_file[i][j][k] =
          (i + NUM_CELLS_Y_2 / 2) * NUM_CELLS_X + (j + NUM_CELLS_X_2 / 2);
      for (unsigned k = 0; k < 4; ++k)
        weights_file[i][j][k] = (double)(k + 1) * 0.1;
    }
  }
}

static void
generate_ref_weights() {

  for (unsigned i = 0, idx = 0; i < NUM_CELLS_Y; ++i) {
    for (unsigned j = 0; j < NUM_CELLS_X; ++j, ++idx) {
      ref_src_address[i][j][0] = 0 + i * (NUM_CELLS_X + 1) + j;
      ref_src_address[i][j][1] = 1 + i * (NUM_CELLS_X + 1) + j;
      ref_src_address[i][j][2] = 0 + (i + 1) * (NUM_CELLS_X + 1) + j;
      ref_src_address[i][j][3] = 1 + (i + 1) * (NUM_CELLS_X + 1) + j;
      for (unsigned k = 0; k < 4; ++k) {
        ref_tgt_address[i][j][k] = idx;
        ref_weights[i][j][k] = 0.25;
      }
    }
  }
  for (unsigned i = 0; i < NUM_CELLS_Y_2; ++i)
    for (unsigned j = 0; j < NUM_CELLS_X_2; ++j)
      for (unsigned k = 0; k < 4; ++k)
        ref_weights
          [tgt_address_file[i][j][k]/NUM_CELLS_X]
          [tgt_address_file[i][j][k]%NUM_CELLS_X][k] = weights_file[i][j][k];
}

#else // defined USE_MPI && defined HAVE_C_NETCDF

int main(void) {
   return EXIT_SKIP_TEST;
}

#endif
