//#define TIMING
//#define VERBOSE
/**
 * @file yac_ioserver.c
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
 *
 */

#if defined USE_MPI && defined USE_XML2

#include <mpi.h>
#include <stdlib.h>
#include <stdio.h>
#include "config_xml.h"
#include "fields.h"
#include "yac_interface.h"

char * fieldName;

void compute_reg2d_decomp ( int num_points[2], int total_nbr_procs, int * nbr_procs );

void set_grid_size ( int truncation, int * NUM_CELLS_X, int * NUM_CELLS_Y );

void get_dimensions ( int block_size[2], int block_pos[2], int cyclic[2],
                      int nbr_points[2], int nbr_cells[2], int nbr_procs[2],
                      int rank, int NUM_CELLS_X, int NUM_CELLS_Y );

int set_connectivity ( int comp_id, int * subdomain_id, int block_size[2],
                       int block_pos[2], int nbr_procs[2], int rank, int cyclic[2], int nbr_points[2],
                       int nbr_cells[2], int NUM_CELLS_X, int NUM_CELLS_Y );

int set_points_and_elements ( int comp_id, int block_size[2], int block_pos[2], int cyclic[2],
                              int nbr_vertices[2], int NUM_CELLS_X, int NUM_CELLS_Y, int * subdomain_id );

int set_fields ( int comp_id, int domain_id, int point_id );

/* ===================================================== */


int main () {

  /* -------------- Initialisation of MPI -------------- */

  MPI_Init (0, NULL);

  /* Initialisation of YAC includes the reading of the XML file */

#ifdef VERBOSE
  printf (". main: calling yac_cinit\n");
#endif

#ifdef TIMING
  double tic, toc, time;
#endif

  yac_cinit ("coupling.xml", "coupling.xsd");

  /* -------------- Component definition -------------- */

#ifdef VERBOSE
  printf (". main: calling yac_cdef_comp\n");
#endif

  int comp_id;
  char * comp_name = "IOSERVER";

  yac_cdef_comp ( comp_name, &comp_id );
#ifdef VERBOSE
  printf ( ". main: defined %s with local comp ID %i \n", "yac_ioserver", comp_id );
#endif

  MPI_Comm local_comm;

  yac_cget_localcomm(&local_comm, comp_id);

#ifdef TIMING
  MPI_Barrier(local_comm);
  tic=MPI_Wtime();
#endif

  int ierror = 0;
  int rank, size;
  int NUM_CELLS_X;
  int NUM_CELLS_Y;

  int point_id;
  
  int domain_id;
  int subdomain_id;
  int nbr_fields;

  MPI_Comm_rank(local_comm,&rank);
  MPI_Comm_size(local_comm,&size);

  /* -------------- Grid definition -------------- 

     supported : ECHAM T21, T31, T42, T63, T85, T106, T127, T159, and T255

     default: 256 x 128

  */

  set_grid_size (21, &NUM_CELLS_X, &NUM_CELLS_Y );

  int total_nbr_cells[2] = {NUM_CELLS_X, NUM_CELLS_Y};
  int nbr_procs[2];

  compute_reg2d_decomp(total_nbr_cells, size, nbr_procs);

  int block_pos[2];
  int block_size[2];
  int nbr_cells[2];
  int cyclic[2];
  int nbr_points[2];

  get_dimensions ( block_size, block_pos, cyclic, nbr_points, nbr_cells, nbr_procs, rank, NUM_CELLS_X, NUM_CELLS_Y );

  point_id = set_points_and_elements ( comp_id, block_size, block_pos, cyclic,
                                       nbr_points, NUM_CELLS_X, NUM_CELLS_Y, &subdomain_id );

  domain_id = set_connectivity ( comp_id, &subdomain_id, block_size, block_pos, nbr_procs,
                                 rank, cyclic, nbr_points, nbr_cells, NUM_CELLS_X, NUM_CELLS_Y );

  /* -------------- Field definition -------------- */

  nbr_fields = set_fields ( comp_id, domain_id, point_id );

  int * field_ids  = malloc ( nbr_fields * sizeof(field_ids) );

  yac_cget_field_ids ( nbr_fields, field_ids );

#ifdef TIMING
  toc=MPI_Wtime();
  time = toc-tic;
  printf ("yac_ioserver: Time for initialisation %f\n", time );
#endif

  /* Search */

#ifdef VERBOSE
  printf (". main: calling yac_csearch\n");
#endif

#ifdef TIMING
  MPI_Barrier(local_comm);
  tic=MPI_Wtime();
#endif

  yac_csearch ( 1, &comp_id, nbr_fields, field_ids, &ierror );

#ifdef TIMING
  toc=MPI_Wtime();
  time = toc-tic;
  printf ("yac_ioserver: Time for search %f\n", time );
#endif

  /* --------------  Time loop -------------- */

  int num_steps = 10;

  for (int step = 0; step < num_steps; ++step) {

#ifdef TIMING
    MPI_Barrier(local_comm);    
    tic=MPI_Wtime();
#endif

    {
      unsigned nbr_hor_cells = nbr_cells[0] * nbr_cells[1];

      int err;
      int info;

      double * recv_data = malloc(nbr_hor_cells * sizeof(*recv_data));

      for (int i = 0; i < nbr_hor_cells; ++i)
        recv_data[i] = -10;

      double *domain_data[1];
      double **collection_data[1] = {domain_data};

      for ( int i = 0; i < nbr_fields; ++i ) {

        domain_data[0] = recv_data;
        yac_cget(field_ids[i], 1, collection_data, &info, &err);

        if (info > 0 && info < 7 ) {
          yac_cget_field_name_from_id ( field_ids[i], fieldName );
          printf ( "ioserver has something to write out for %s\n", fieldName);
        }
      }
      free(recv_data);
    }

#ifdef TIMING
    toc=MPI_Wtime();
    time = toc-tic;
    printf ("yac_ioserver: Time for pong %f\n", time );
#endif

  }

  /* -------------- Finalising and cleanup -------------- */

  yac_cfinalize();

  MPI_Finalize();

  free(field_ids);

  return EXIT_SUCCESS;

}

/* ----------------------------------------------------------------------- */

void compute_reg2d_decomp ( int num_points[2],
                            int total_nbr_procs,
                            int * nbr_procs) {

  int flag = num_points[0] > num_points[1];
  float ratio = (flag)?((float)(num_points[0]) / (float)(num_points[1])) :
                ((float)(num_points[1]) / (float)(num_points[1]));

  int prev_nbr_procs[2];
  float curr_proc_ratio, prev_proc_ratio;

  prev_nbr_procs[!flag] = total_nbr_procs;
  prev_nbr_procs[flag] = 1;

  prev_proc_ratio = total_nbr_procs;
  curr_proc_ratio = total_nbr_procs;

  for (int i = total_nbr_procs-1; i > 0; --i) {

    if (total_nbr_procs%i == 0) {

      curr_proc_ratio = (float)(i) / (float)(total_nbr_procs/i);

      if (fabs(ratio - curr_proc_ratio) < fabs(ratio - prev_proc_ratio)) {
        prev_nbr_procs[!flag] = i;
        prev_nbr_procs[flag] = total_nbr_procs/i;
        prev_proc_ratio = curr_proc_ratio;
      }
    }
  }

  nbr_procs[0] = prev_nbr_procs[0];
  nbr_procs[1] = prev_nbr_procs[1];
}

/* ----------------------------------------------------------------------- */

int set_connectivity ( int comp_id,
                       int * subdomain_id,
                       int block_size[2],
                       int block_pos[2],
                       int nbr_procs[2],
                       int rank,
                       int cyclic[2],
                       int nbr_points[2],
                       int nbr_cells[2],
                       int NUM_CELLS_X,
                       int NUM_CELLS_Y ) {

  int domain_id;

  int * global_global_cell_id = malloc(NUM_CELLS_Y * (NUM_CELLS_X + 2) * sizeof(*global_global_cell_id));
  int * global_global_cell_id_rank = malloc(NUM_CELLS_Y * (NUM_CELLS_X + 2) * sizeof(*global_global_cell_id_rank));
  int * global_global_corner_id = malloc((NUM_CELLS_Y + 1) * (NUM_CELLS_X + 3) * sizeof(*global_global_corner_id));

  for (int j = 0, id = 0; j < NUM_CELLS_Y; ++j) {

    for (int i = 1; i <= NUM_CELLS_X; ++i) {

      global_global_cell_id[j * (NUM_CELLS_X + 2) + i] = id;
      global_global_cell_id_rank[j * (NUM_CELLS_X + 2) + i] =
        (id%NUM_CELLS_X) / block_size[0] + ((id/NUM_CELLS_X) / block_size[1]) * nbr_procs[0];
      id++;
    }
  }
  for (int i = 0; i < NUM_CELLS_Y; ++i) {
    global_global_cell_id[i * (NUM_CELLS_X + 2) + 0] = global_global_cell_id[i * (NUM_CELLS_X + 2) + NUM_CELLS_X];
    global_global_cell_id_rank[i * (NUM_CELLS_X + 2) + 0] = global_global_cell_id_rank[i * (NUM_CELLS_X + 2) + NUM_CELLS_X];
    global_global_cell_id[i * (NUM_CELLS_X + 2) + NUM_CELLS_X+1] = global_global_cell_id[i * (NUM_CELLS_X + 2) + 1];
    global_global_cell_id_rank[i * (NUM_CELLS_X + 2) + NUM_CELLS_X+1] = global_global_cell_id_rank[i * (NUM_CELLS_X + 2) + 1];
  }

  if (nbr_procs[0] == 1) {

    for (int j = 0, id = 0; j < NUM_CELLS_Y + 1; ++j) {

      for (int i = 1; i <= NUM_CELLS_X; ++i)
        global_global_corner_id[j * (NUM_CELLS_X + 3) + i] = id++;
    }

  } else {

    for (int j = 0, id = 0; j < NUM_CELLS_Y + 1; ++j) {

      for (int i = 1; i <= NUM_CELLS_X + 1; ++i)
        global_global_corner_id[j * (NUM_CELLS_X + 3) + i] = id++;
    }

    for (int i = 0; i < NUM_CELLS_Y + 1; ++i) {

      global_global_corner_id[i * (NUM_CELLS_X + 3) + 0] = global_global_corner_id[i * (NUM_CELLS_X + 3) + NUM_CELLS_X + 1];
      global_global_corner_id[i * (NUM_CELLS_X + 3) + NUM_CELLS_X + 2] = global_global_corner_id[i * (NUM_CELLS_X + 3) + 1];
    }
  }

  for (int i = 0; i < (NUM_CELLS_Y)*(NUM_CELLS_X + 2); ++i)
    if(global_global_cell_id_rank[i] == rank) global_global_cell_id_rank[i] = -1;

  int * local_global_cell_id = malloc(nbr_cells[1] * nbr_cells[0] * sizeof(*local_global_cell_id));
  int * local_global_cell_id_rank = malloc(nbr_cells[1] * nbr_cells[0] * sizeof(*local_global_cell_id_rank));
  int * local_global_corner_id = malloc(nbr_points[1] * nbr_points[0] * sizeof(*local_global_corner_id));
  int * local_global_corner_id_rank = malloc(nbr_points[1] * nbr_points[0] * sizeof(*local_global_corner_id_rank));

  int offset_x, offset_y;

  if (cyclic[0])
    offset_x = 1;
  else
    offset_x = block_size[0] * block_pos[0];
  offset_y = block_size[1] * block_pos[1] - (block_pos[1] != 0);

  for (int j = 0; j < nbr_cells[1]; ++j) {
    for (int i = 0; i < nbr_cells[0]; ++i) {
      local_global_cell_id[j * nbr_cells[0] + i] = global_global_cell_id[(j+offset_y) * (NUM_CELLS_X + 2) + i+offset_x];
      local_global_cell_id_rank[j * nbr_cells[0] + i] = global_global_cell_id_rank[(j+offset_y) * (NUM_CELLS_X + 2) +i+offset_x];
    }
  }

  free(global_global_cell_id_rank);
  free(global_global_cell_id);

  for (int j = 0; j < nbr_points[1]; ++j)
    for (int i = 0; i < nbr_points[0]; ++i)
      local_global_corner_id[j * nbr_points[0] + i] = global_global_corner_id[(j+offset_y) * (NUM_CELLS_X + 3) +i+offset_x];

  free(global_global_corner_id);

  for (int j = 0; j < nbr_points[1]; ++j)
    for (int i = 0; i < nbr_points[0]; ++i)
      local_global_corner_id_rank[j * nbr_points[0] + i] = -1;

  for (int i = 0; i < nbr_points[0]-2; ++i) {
    local_global_corner_id_rank[0 * nbr_points[0] + i] =
            local_global_cell_id_rank[0 * nbr_cells[0] + i];
    local_global_corner_id_rank[(nbr_points[1]-1) * nbr_points[0] + i] =
            local_global_cell_id_rank[(nbr_cells[1]-1) * nbr_cells[0] + i];
  }
  for (int j = 0; j < nbr_points[1]-2; ++j) {
    local_global_corner_id_rank[j * nbr_points[0] + 0] =
            local_global_cell_id_rank[j * nbr_cells[0] + 0];
    local_global_corner_id_rank[j * nbr_points[0] + nbr_points[0]-1] =
            local_global_cell_id_rank[j * nbr_cells[0] + nbr_cells[0]-1];
  }

  local_global_corner_id_rank[(nbr_points[1]-1) * nbr_points[0] + nbr_points[0]-1] =
            local_global_cell_id_rank[(nbr_cells[1]-1) * nbr_cells[0] + nbr_cells[0] - 1];

  local_global_corner_id_rank[(nbr_points[1]-2) * nbr_points[0] + 0] =
            local_global_cell_id_rank[(nbr_cells[1]-2) * nbr_cells[0] + 0];

  local_global_corner_id_rank[0 * nbr_points[0] + nbr_points[0] - 2] =
            local_global_cell_id_rank[0 * nbr_cells[0] + nbr_cells[0] - 2];

  local_global_corner_id_rank[(nbr_points[1]-2) * nbr_points[0] + nbr_points[0]-1] =
            local_global_cell_id_rank[(nbr_cells[1]-2) * nbr_cells[0] + nbr_cells[0] - 1];

  local_global_corner_id_rank[(nbr_points[1]-1) * nbr_points[0] + nbr_points[0]-2] =
            local_global_cell_id_rank[(nbr_cells[1]-1) * nbr_cells[0] + nbr_cells[0] - 2];

  yac_cdef_index_location ( *subdomain_id, nbr_cells[1]*nbr_cells[0], CELL,
                            local_global_cell_id, local_global_cell_id_rank );

  yac_cdef_index_location ( *subdomain_id, nbr_points[1]*nbr_points[0], CORNER,
                            local_global_corner_id, local_global_corner_id_rank );

  yac_cconnect_subdomains ( comp_id, 1, subdomain_id, &domain_id );

  free(local_global_corner_id_rank);
  free(local_global_corner_id);
  free(local_global_cell_id_rank);
  free(local_global_cell_id);

  return domain_id;
}

/* ----------------------------------------------------------------------- */

int set_points_and_elements ( int comp_id,
                              int block_size[2],
                              int block_pos[2],
                              int cyclic[2],
                              int nbr_vertices[2],
                              int NUM_CELLS_X,
                              int NUM_CELLS_Y,
                              int * subdomain_id ) {

  double * global_x_vertices = malloc((NUM_CELLS_X+3) * sizeof(*global_x_vertices));
  double * global_y_vertices = malloc((NUM_CELLS_Y+1) * sizeof(*global_y_vertices));;
  double * x_vertices;
  double * y_vertices;
  double * x_points;
  double * y_points;

  int point_id;

  for (int i = 0; i < NUM_CELLS_X+3; ++i)
    global_x_vertices[i] = 0.0 + (360.0 / ((double)NUM_CELLS_X)) * (double)(i-1);
  for (int i = 0; i < NUM_CELLS_Y; ++i)
    global_y_vertices[i] = -90.0 + (180.0 / ((double)NUM_CELLS_Y)) * (double)i;
  global_y_vertices[NUM_CELLS_Y] = 90.0;

  if (cyclic[0])
    x_vertices = x_points = global_x_vertices + 1;
  else
    x_vertices = x_points = global_x_vertices + block_size[0] * block_pos[0];

  y_vertices = y_points = global_y_vertices + block_size[1] * block_pos[1];

  if (block_pos[1] != 0) {
    y_vertices -= 1;
    y_points -= 1;
  }

  yac_cdef_subdomain ( comp_id, "grid1", subdomain_id );

  yac_cdef_elements_reg2d ( *subdomain_id, nbr_points, cyclic, x_vertices, y_vertices);

  yac_cdef_points_reg2d ( *subdomain_id, nbr_cells, CELL, x_points, y_points, &point_id );

  free(global_x_vertices);
  free(global_y_vertices);

  return point_id;

}

/* ----------------------------------------------------------------------- */

int set_fields ( int comp_id,
                 int domain_id,
                 int point_id ) {

  int xml_comp_id        = yac_xml_get_component_id_by_component_name ( "IOSERVER" );
  int xml_nbr_of_couples = yac_xml_get_number_of_couples ();
  int xml_nbr_transients = yac_xml_get_number_of_transient_grid_refs_by_component_id ( xml_comp_id );

  int field_id;

  int field_index = 0;

  for ( int index = 0; index < xml_nbr_transients; index++ ) {

    int xml_transient_grid_ref_id =
        yac_xml_get_transient_grid_ref_id_by_component_id ( xml_comp_id, index );

    int xml_transient_id          =
        yac_xml_get_transient_id_by_transient_grid_ref_id_by_component_id ( xml_comp_id, xml_transient_grid_ref_id );

    // this works under the assumption that component xml_comp_id (ioserver) is only target in one xml couple

    for ( int couple_index = 0; couple_index < xml_nbr_of_couples; couple_index++ ) {
      int xml_target_comp_id = yac_xml_get_target_component_id ( couple_index, index );
      if ( xml_comp_id == xml_target_comp_id ) {
        field_index++;
        const char * xml_transient_standard_name =
            yac_xml_get_transient_standard_name_by_transient_id ( xml_transient_id );
        yac_cdef_field ( xml_transient_standard_name, comp_id, domain_id, &point_id, NULL, 1, &field_id );
        printf("defined field with standard name %s \n", xml_transient_standard_name);
      }
    }
  }
  return field_index;
}

/* ----------------------------------------------------------------------- */

void set_grid_size ( int truncation,
                     int * NUM_CELLS_X,
                     int * NUM_CELLS_Y ) {

  switch (truncation) {

  case (21):

    {
      *NUM_CELLS_X = 64;
      *NUM_CELLS_Y = 32;
      break;
    }

  case (31):

    {
      *NUM_CELLS_X = 96;
      *NUM_CELLS_Y = 48;
      break;
    }

  case (42):

    {
      *NUM_CELLS_X = 128;
      *NUM_CELLS_Y = 64;
      break;
    }

  case (63):

    {
      *NUM_CELLS_X = 192;
      *NUM_CELLS_Y = 96;
      break;
    }

  case (85):

    {
      *NUM_CELLS_X = 256;
      *NUM_CELLS_Y = 128;
      break;
    }

  case (106):

    {
      *NUM_CELLS_X = 320;
      *NUM_CELLS_Y = 160;
      break;
    }

  case (127):

    {
      *NUM_CELLS_X = 384;
      *NUM_CELLS_Y = 192;
      break;
    }

  case (159):

    {
      *NUM_CELLS_X = 480;
      *NUM_CELLS_Y = 240;
      break;
    }

  case (255):

    {
      *NUM_CELLS_X = 768;
      *NUM_CELLS_Y = 384;
      break;
    }

  default:

    {
      *NUM_CELLS_X = 256;
      *NUM_CELLS_Y = 128;
      break;
    }

  };

}

/* ----------------------------------------------------------------------- */

void get_dimensions ( int block_size[2],
                      int block_pos[2],
                      int cyclic[2],
                      int nbr_points[2],
                      int nbr_cells[2],
                      int nbr_procs[2],
                      int rank,
                      int NUM_CELLS_X,
                      int NUM_CELLS_Y ) {

  block_pos[0] = rank%nbr_procs[0];
  block_pos[1] = rank/nbr_procs[0];
  block_size[0] = (NUM_CELLS_X + nbr_procs[0] - 1)/nbr_procs[0];
  block_size[1] = (NUM_CELLS_Y + nbr_procs[1] - 1)/nbr_procs[1];
  nbr_cells[0] = MIN(block_size[0], NUM_CELLS_X - block_size[0] * block_pos[0]);
  nbr_cells[1] = MIN(block_size[1], NUM_CELLS_Y - block_size[1] * block_pos[1]);
  cyclic[0] = nbr_procs[0] == 1;
  cyclic[1] = 0;

  // halo
  if (!cyclic[0])
    nbr_cells[0] += 2;
  if (nbr_procs[1] > 1) {

    nbr_cells[1] += 1;

    if ((block_pos[1] != 0) && (block_pos[1] != nbr_procs[1]-1))
      nbr_cells[1] += 1;
  }

  if (cyclic[0])
    nbr_points[0] = nbr_cells[0];
  else
    nbr_points[0] = nbr_cells[0]+1;

  nbr_points[1] = nbr_cells[1] + 1;

}

/* ----------------------------------------------------------------------- */

#else

#include <stdlib.h>
#include <stdio.h>
int main () {
  printf ("Examples requires compiling for use with MPI and XML.\n");
  return EXIT_FAILURE;
}
#endif
