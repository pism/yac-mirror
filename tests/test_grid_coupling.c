/**
 * @file test_dep_list.c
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

#ifdef USE_MPI
#include <mpi.h>
#endif

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "tests.h"
#include "interface.h"
#include "points.h"

const char * fieldName[] = { "AtoB",
                             "BtoA"};

char * xml_filename = "coupling_grid.xml";
char * xsd_filename = "coupling.xsd";

const int no_of_fields = 2;


int i, j, info, ierror;
int comp_id;
int comp_ids[1];

int cell_point_id;

const int nbr_subdomain_ids = 1;
int subdomain_ids[1];
int domain_id;
int subdomain_id;

int nbr_fields;

double * send_buffer;
double * buffer_lonv;
double * buffer_latv;

int * cell_to_vertex;

int * global_index;
int * owner_local;

int * field_id;

void dummy_compA ();
void dummy_compB ();

int main (void) {

  int size, rank;

#ifdef USE_MPI
  MPI_Init (0, NULL);

  MPI_Comm_rank ( MPI_COMM_WORLD, &rank );
  MPI_Comm_size ( MPI_COMM_WORLD, &size );

  switch ( rank ) {

  case 0:
    dummy_compA ( );
    break;

  case 1:
    dummy_compB ( );
    break;

  default:
    PUT_ERR("Too many processes have been launched\n");
    return TEST_EXIT_CODE;
  }

  MPI_Finalize ();
#endif

  return TEST_EXIT_CODE;
}

/* -------------------------------------------------------------------- */

#ifdef USE_MPI

void dummy_compA () {

  int size, rank;

  MPI_Comm local_comm;

  char * comp_name = "dummy_compA";
  char * grid_name = "dummy_compA_grid";

  // Initialise the coupler
  yac_cinit ( xml_filename, xsd_filename );

  // Inform the coupler about what we are
  yac_cdef_comp ( comp_name, &comp_id );
  comp_ids[0] = comp_id;

  yac_cget_localcomm ( &local_comm, comp_id );

  MPI_Comm_rank ( local_comm, &rank );
  MPI_Comm_size ( local_comm, &size );

  int lenstr = (int) strlen(comp_name);
  yac_redirstdout ( comp_name, lenstr, 1, rank, size, &ierror );

  // Announce one subdomain (patch) to the coupler
  yac_cdef_subdomain ( comp_id, grid_name, &subdomain_id );

  subdomain_ids[0] = subdomain_id;

  int nbr_cells = 20;
  int nbr_vertices_per_cell = 12;
  int *num_vertices_per_cell;
  int nbr_vertices = nbr_vertices_per_cell * nbr_cells;

  // Connectivity

  cell_to_vertex = malloc ( nbr_vertices * sizeof(*cell_to_vertex) );
  num_vertices_per_cell = malloc ( nbr_cells * sizeof(*num_vertices_per_cell) );

  for ( i = 0; i < nbr_vertices; ++ i )
    cell_to_vertex[i] = i;

  buffer_lonv = malloc ( nbr_vertices * sizeof(*buffer_lonv) );
  buffer_latv = malloc ( nbr_vertices * sizeof(*buffer_latv) );

  // Read in grid data

  FILE *inData;
  char * inputFile = "mesh_compA_exact.txt";

  char* inFormat0 = "%s %*s %*s";
  char* inFormat1 = "%*10c %lf";
  char* inFormat2 = "%*10c %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf";

  if ((inData=fopen(inputFile, "r")) == NULL) {
      printf("Cannot open file.\n");
      exit(1);
  }

  double buffer_lon[20];
  double buffer_lat[20];

  double buffer[4];

  int ieof = !EOF;

  char dummy_string[32];

  //skip first three lines
  for ( i = 0; i < 3; ++i )
    ieof = fscanf (inData, inFormat0, dummy_string);

  for ( i = 0; i < nbr_cells; ++i ) {
    ieof = fscanf ( inData, inFormat1, &buffer_lon[i] );
    printf ("point buffer_lat %i : %lf \n", i, buffer_lon[i]);
   }

  for ( i = 0; i < nbr_cells; ++i ) {
    ieof = fscanf ( inData, inFormat2,
                    &buffer[0], &buffer[1], &buffer[2], &buffer[3],
                    &buffer[4], &buffer[5], &buffer[6], &buffer[7],
                    &buffer[8], &buffer[9], &buffer[10], &buffer[11] );

    for ( j = 0; j < nbr_vertices_per_cell; ++j ) {
      buffer_lonv[i*nbr_vertices_per_cell+j] = buffer[j];
      printf ("vertex buffer_lonv %i : %lf \n", i*nbr_vertices_per_cell+j, buffer[j]);
    }
  }

  for ( i = 0; i < nbr_cells; ++i ) {
    ieof = fscanf ( inData, inFormat1, &buffer_lat[i] );
    printf ("point buffer_lat %i : %lf \n", i, buffer_lat[i]);
  }

  for ( i = 0; i < nbr_cells; ++i ) {
    ieof = fscanf ( inData, inFormat2,
                    &buffer[0], &buffer[1], &buffer[2], &buffer[3],
                    &buffer[4], &buffer[5], &buffer[6], &buffer[7],
                    &buffer[8], &buffer[9], &buffer[10], &buffer[11] );

    for ( j = 0; j < nbr_vertices_per_cell; ++j ) {
      buffer_latv[i*nbr_vertices_per_cell+j] = buffer[j];
      printf ("vertex buffer_latv %i : %f \n", i*nbr_vertices_per_cell+j, buffer[j]);
    }

  }

  fclose (inData);

  // Description of elements

  for ( i = 0; i < nbr_cells; ++i ) num_vertices_per_cell[i] = nbr_vertices_per_cell;

  yac_cdef_elements_unstruct ( subdomain_id,
                               nbr_vertices,
                               nbr_cells,
                               num_vertices_per_cell,
                               buffer_lonv,
                               buffer_latv,
                               cell_to_vertex );

  free (cell_to_vertex);
  free (num_vertices_per_cell);

  free ( buffer_lonv );
  free ( buffer_latv );

  // Center points in cells

  yac_cdef_points_unstruct ( subdomain_id,
                             nbr_cells,
                             CELL,
                             buffer_lon,
                             buffer_lat,
                             &cell_point_id );


  // Decomposition information

  global_index = malloc ( nbr_cells * sizeof(*global_index) ) ;
  owner_local  = malloc ( nbr_cells * sizeof(*owner_local) );

  for ( i = 0; i < nbr_cells; ++i ) {
    global_index[i] = i;
    owner_local[i] = -1;
  }

  yac_cdef_index_location ( subdomain_id,
                            nbr_cells,
                            CELL,
                            global_index,
                            owner_local );

  free( global_index );
  free( owner_local );

  // Connect subdomains

  yac_cconnect_subdomains ( comp_id,
                            nbr_subdomain_ids,
                            subdomain_ids,
                            &domain_id );

  // Define fields

  field_id = malloc ( no_of_fields * sizeof(*field_id));

  for ( i = 0; i < no_of_fields; ++i )
    yac_cdef_field ( fieldName[i],
                     comp_id,
                     domain_id,
                     &cell_point_id,
                     NULL,
                     1,
                     &field_id[i] );

  // Invoke the search

  yac_csearch ( 1, comp_ids, no_of_fields, field_id, &ierror );

  // Data exchange

  send_buffer = malloc (nbr_cells * sizeof (*buffer) );

  // Send fields to compB
  // --------------------

  {
    double *point_set_data[1];
    double **domain_data[1];
    double ***collection_data[1];

    point_set_data[0] = send_buffer;
    domain_data[0] = &(point_set_data[0]);
    collection_data[0] = &(domain_data[0]);

    // AtoB

    for ( i = 0; i < nbr_cells; ++i ) send_buffer[0*nbr_cells+i] = 10.1;

    yac_cput ( field_id[0], 1, collection_data, &info, &ierror );

  }

  //
  // Receive fields from compB
  // -------------------------

  {
    double *domain_data[1];
    double **collection_data[1];

    domain_data[i] = send_buffer + i * nbr_cells;
    collection_data[i] = &(domain_data[i]);

    // BtoA

    yac_cget ( field_id[1], 1, collection_data, &info, &ierror );

  }

  free (send_buffer);
  free (field_id);

  yac_cfinalize ();

}

/* -------------------------------------------------------------------- */

void dummy_compB () {

  int size, rank;

  MPI_Comm local_comm;

  char * comp_name = "dummy_compB";
  char * grid_name = "dummy_compB_grid";

  // Initialise the coupler
  yac_cinit ( xml_filename, xsd_filename );

  // Inform the coupler about what we are
  yac_cdef_comp ( comp_name, &comp_id );
  comp_ids[0] = comp_id;

  yac_cget_localcomm ( &local_comm, comp_id );

  MPI_Comm_rank ( local_comm, &rank );
  MPI_Comm_size ( local_comm, &size );

  int lenstr = (int) strlen(comp_name);
  yac_redirstdout ( comp_name, lenstr, 1, rank, size, &ierror );

  // Announce one subdomain (patch) to the coupler
  yac_cdef_subdomain ( comp_id, grid_name, &subdomain_id );

  subdomain_ids[0] = subdomain_id;

  /* Define compB grid */

  int nbr_vertices[2];
  int nbr_points[2] = {20, 32};
  int cyclic[2] = {0,0};

  double dx = 0.1;

  nbr_vertices[0] = nbr_points[0] + 1;
  nbr_vertices[1] = nbr_points[1] + 1;

  buffer_lonv = malloc ( nbr_vertices[0] * sizeof(*buffer_lonv) );
  buffer_latv = malloc ( nbr_vertices[1] * sizeof(*buffer_latv) );

  // Description of reg2d elements

  buffer_lonv[0] = 265.6 - 0.5 * dx;
  buffer_latv[0] =  58.5 - 0.5 * dx;

  for ( i = 1; i < nbr_vertices[0]; ++i )
    buffer_lonv[i] = buffer_lonv[i-1] + dx;

  for ( i = 1; i < nbr_vertices[1]; ++i )
    buffer_latv[i] = buffer_latv[i-1] + dx;

  yac_cdef_elements_reg2d ( subdomain_id,
                            nbr_points,
                            cyclic,
                            buffer_lonv,
                            buffer_latv );

  // Center points in cells

  buffer_lonv[0] = 265.6;
  buffer_latv[0] =  58.5;

  for ( i = 1; i < nbr_points[0]; ++i ) 
    buffer_lonv[i] = buffer_lonv[i-1] + dx;

  for ( i = 1; i < nbr_points[1]; ++i ) 
    buffer_latv[i] = buffer_latv[i-1] + dx;

  yac_cdef_points_reg2d ( subdomain_id,
                          nbr_points,
                          CELL,
                          buffer_lonv,
                          buffer_latv,
                          &cell_point_id );

  free ( buffer_lonv );
  free ( buffer_latv );

  // Decomposition information

  int nbr_cells =  nbr_points[0] * nbr_points[1];

  global_index = malloc ( nbr_cells * sizeof(*global_index) ) ;
  owner_local  = malloc ( nbr_cells * sizeof(*owner_local) );

  for ( j = 0; j < nbr_points[1]; ++j ) {
     for ( i = 0; i < nbr_points[0]; ++i ) {
       global_index[j*nbr_points[0]+i] = j*nbr_points[0]+i;
       owner_local[j*nbr_points[0]+i] = -1;
     }
  }

  yac_cdef_index_location ( subdomain_id,
                            nbr_cells,
                            CELL,
                            global_index,
                            owner_local );

  free( global_index );
  free( owner_local );

  // Connect subdomains

  printf ("compB connect subdomains: %i %i %i \n", comp_id, nbr_subdomain_ids, subdomain_ids[0]);
  fflush(stdout);
  yac_cconnect_subdomains ( comp_id,
                            nbr_subdomain_ids,
                            subdomain_ids,
                            &domain_id );
  printf ("compB connected subdomains\n");
  fflush(stdout);

  // Define fields

  field_id = malloc ( no_of_fields * sizeof(*field_id));

  for ( i = 0; i < 2; ++i )
    yac_cdef_field ( fieldName[i],
                     comp_id,
                     domain_id,
                     &cell_point_id,
                     NULL,
                     1,
                     &field_id[i] );

  // Invoke the search

  yac_csearch ( 1, comp_ids, no_of_fields, field_id, &ierror );

 // Data exchange

  send_buffer = malloc ( nbr_cells * sizeof (*send_buffer) );

  // Send fields from compB to compA
  // ------------------------------------

  {
    double *point_set_data[1];
    double **domain_data[1];
    double ***collection_data[1];

    point_set_data[0] = send_buffer;
    domain_data[0] = &(point_set_data[0]);
    collection_data[0] = &(domain_data[0]);

    // BtoA

    for ( i = 0; i < nbr_cells; ++i ) send_buffer[0*nbr_cells+i] = 110.1;

    yac_cput ( field_id[1], 1, collection_data, &info, &ierror );

  }

  // Receive fields from compA
  // ------------------------------

  {
    double *domain_data[1];
    double **collection_data[1];

    domain_data[0] = send_buffer;
    collection_data[0] = &(domain_data[0]);

    // AtoB

    yac_cget ( field_id[0], 2, collection_data, &info, &ierror );

  }

  free (send_buffer);
  free (field_id);

  yac_cfinalize ();

}

/* -------------------------------------------------------------------- */

#endif


