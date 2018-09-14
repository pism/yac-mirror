// #define VERBOSE

/**
 * @file ICON_toy_unstruct_2.c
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

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#if defined USE_MPI && defined HAVE_C_NETCDF
#include <mpi.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include "config_xml.h"
#include "tests.h"
#include "utils.h"
#include "component.h"
#include "fields.h"
#include "yac_interface.h"
#include "geometry.h"
#include "vtk_output.h"
#include "read_mpiom_grid.h"

/* ------------------------------------------------- */

/* For simplicity we define the same 8 fields that are in the xml file */

const char * fieldName[] = {"reg2d_conserv_field_out",
                            "unstruct_conserv_field_out",
                            "unstruct_2_conserv_field_out",
                            "cube_conserv_field_out",
                            "reg2d_avg_field_out",
                            "unstruct_avg_field_out",
                            "unstruct_2_avg_field_out",
                            "cube_avg_field_out",
                            "reg2d_patch_field_out",
                            "unstruct_patch_field_out",
                            "unstruct_2_patch_field_out",
                            "cube_patch_field_out",
                            "reg2d_hcsbb_field_out",
                            "unstruct_hcsbb_field_out",
                            "unstruct_2_hcsbb_field_out",
                            "cube_hcsbb_field_out",
                            "reg2d_2nd_conserv_field_out",
                            "unstruct_2nd_conserv_field_out",
                            "unstruct_2_2nd_conserv_field_out",
                            "cube_2nd_conserv_field_out"};

void read_part_mpiom_grid_information(const char * filename, int * nbr_vertices,
                                      int * nbr_cells, int ** num_vertices_per_cell,
                                      int ** cell_to_vertex, double ** x_vertices,
                                      double ** y_vertices, double ** x_cells,
                                      double ** y_cells, int ** global_cell_id,
                                      int ** cell_mask,
                                      int ** global_cell_id_rank, int ** global_corner_id,
                                      int ** global_corner_id_rank, int rank, int size);

int main (int argc, char *argv[]) {

#ifdef USE_XML2

  // Initialisation of MPI

  MPI_Init (0, NULL);

  /* The initialisation phase includes the reading of the XML file */
#ifdef VERBOSE
  printf (". main: calling yac_cinit\n");
#endif

  double tic, toc, time;

  MPI_Barrier(MPI_COMM_WORLD);

  tic=MPI_Wtime();

  char * configFilename = "coupling_icon.xml";
  if ( argc > 2 ) configFilename = argv[2];
#ifdef VERBOSE
  printf ( "coupling configuration file: %s\n",configFilename);
#endif
  yac_cinit (configFilename, "coupling.xsd");

  /* The usual component definition, here for two sequential components on the same process */

#ifdef VERBOSE
  printf (". main: calling yac_cdef_comp\n");
#endif

  int comp_id;
  char * comp_name = "MPIOM";

  yac_cdef_comp ( comp_name, &comp_id );
#ifdef VERBOSE
  printf ( ". main: defined %s with local comp ID %i \n", "MPIOM", comp_id );
#endif

  MPI_Comm local_comm;

  yac_cget_localcomm(&local_comm, comp_id);

  int rank, size;

  MPI_Comm_rank(local_comm,&rank);

  MPI_Comm_size(local_comm,&size);

  int ierror = 0;

  int nbr_fields = 1;
  int global_comp_id;
  int cell_point_id;
  int corner_point_id;

  int field_ids[20];
  int domain_id;
  int subdomain_id;

  struct component * component;

  /* Grid definition for the third component (MPIOM) */

  char * filename = "TP04_lsm.nc";
  //char * filename = "TP10_lsm.nc";
  //char * filename = "GR30_lsm.nc";
  if ( argc > 1 ) filename = argv[1];
  printf ( "MPIOM input grid file: %s\n",filename );

  int nbr_vertices;
  int nbr_cells;
  int * num_vertices_per_cell;
  int * cell_to_vertex;

  int * cell_mask;

  double * x_vertices;
  double * y_vertices;
  double * x_cells;
  double * y_cells;

  int * global_cell_id;
  int * global_cell_id_rank;
  int * global_corner_id;
  int * global_corner_id_rank;

  read_part_mpiom_grid_information(filename, &nbr_vertices, &nbr_cells,
                                   &num_vertices_per_cell, &cell_to_vertex,
                                   &x_vertices, &y_vertices, &x_cells,
                                   &y_cells, &global_cell_id,
                                   &cell_mask,
                                   &global_cell_id_rank, &global_corner_id,
                                   &global_corner_id_rank, rank, size);

  double * x_points, * y_points;

  x_points = x_vertices;
  y_points = y_vertices;

  double * x_center, * y_center;

  x_center = x_cells;
  y_center = y_cells;

  yac_cdef_subdomain ( comp_id, "mpiom_grid", &subdomain_id );

  yac_cdef_elements_unstruct ( subdomain_id, nbr_vertices, nbr_cells, num_vertices_per_cell,
                               x_vertices, y_vertices, cell_to_vertex );

  yac_cdef_points_unstruct ( subdomain_id, nbr_vertices, CORNER, x_points, y_points, &corner_point_id );
  yac_cdef_points_unstruct ( subdomain_id, nbr_cells, CELL, x_center, y_center, &cell_point_id );

  yac_cdef_index_location ( subdomain_id, nbr_cells, CELL, global_cell_id, global_cell_id_rank );
  yac_cdef_index_location ( subdomain_id, nbr_vertices, CORNER, global_corner_id, global_corner_id_rank );

  int mask_id[3];

  yac_cdef_mask ( cell_mask, cell_point_id, &mask_id[0] );

  yac_cconnect_subdomains ( comp_id, 1, &subdomain_id, &domain_id );

  /* Field definition for the third component (MPIOM) */

  component = yac_unique_id_to_pointer(comp_id);
  global_comp_id = yac_component_get_global_id(component);

  nbr_fields = yac_xml_get_number_of_transient_grid_refs_by_component_id(global_comp_id);
#ifdef VERBOSE
  printf (". main: number of fields in component %i is %i\n", global_comp_id, nbr_fields);
#endif

  for (unsigned i = 0; i < 4; ++i)
    yac_cdef_field(fieldName[i+0], comp_id, domain_id, &cell_point_id, &mask_id[0], 1, &field_ids[i+0]);
  for (unsigned i = 0; i < 4; ++i)
    yac_cdef_field(fieldName[i+4], comp_id, domain_id, &corner_point_id, NULL, 1, &field_ids[i+4]);
  for (unsigned i = 0; i < 4; ++i)
    yac_cdef_field(fieldName[i+8], comp_id, domain_id, &cell_point_id, &mask_id[0], 1, &field_ids[i+8]);
  for (unsigned i = 0; i < 4; ++i)
    yac_cdef_field(fieldName[i+12], comp_id, domain_id, &cell_point_id, &mask_id[0], 1, &field_ids[i+12]);
  for (unsigned i = 0; i < 4; ++i)
    yac_cdef_field(fieldName[i+16], comp_id, domain_id, &cell_point_id, &mask_id[0], 1, &field_ids[i+16]);

  toc=MPI_Wtime();
  time = toc-tic;
  printf ("ICON_unstruct2: Time for initialisation %f\n", time );

  /* Search. */

#ifdef VERBOSE
  printf (". main: calling yac_csearch\n");
#endif

  MPI_Barrier(MPI_COMM_WORLD);

  tic=MPI_Wtime();

  yac_csearch ( 1, &comp_id, nbr_fields, field_ids, &ierror );

  toc=MPI_Wtime();
  time = toc-tic;
  printf ("ICON_unstruct2: Time for search %f\n", time );

  double * conserv_in_reg2d_point_data = malloc(nbr_cells * sizeof(*conserv_in_reg2d_point_data));
  double * conserv_in_unstruct_point_data = malloc(nbr_cells * sizeof(*conserv_in_unstruct_point_data));
  double * conserv_in_cube_point_data = malloc(nbr_cells * sizeof(*conserv_in_cube_point_data));

  double * avg_in_reg2d_point_data = malloc(nbr_vertices * sizeof(*avg_in_reg2d_point_data));
  double * avg_in_unstruct_point_data = malloc(nbr_vertices * sizeof(*avg_in_unstruct_point_data));
  double * avg_in_cube_point_data = malloc(nbr_vertices * sizeof(*avg_in_cube_point_data));

  double * patch_in_reg2d_point_data = malloc(nbr_cells * sizeof(*patch_in_reg2d_point_data));
  double * patch_in_unstruct_point_data = malloc(nbr_cells * sizeof(*patch_in_unstruct_point_data));
  double * patch_in_cube_point_data = malloc(nbr_cells * sizeof(*patch_in_cube_point_data));

  double * hcsbb_in_reg2d_point_data = malloc(nbr_cells * sizeof(*hcsbb_in_reg2d_point_data));
  double * hcsbb_in_unstruct_point_data = malloc(nbr_cells * sizeof(*hcsbb_in_unstruct_point_data));
  double * hcsbb_in_cube_point_data = malloc(nbr_cells * sizeof(*hcsbb_in_cube_point_data));

  double * conserv_2nd_in_reg2d_point_data = malloc(nbr_cells * sizeof(*conserv_2nd_in_reg2d_point_data));
  double * conserv_2nd_in_unstruct_point_data = malloc(nbr_cells * sizeof(*conserv_2nd_in_unstruct_point_data));
  double * conserv_2nd_in_cube_point_data = malloc(nbr_cells * sizeof(*conserv_2nd_in_cube_point_data));

  for (unsigned i = 0; i < nbr_cells; ++i) {
    conserv_in_reg2d_point_data[i] = -10;
    conserv_in_unstruct_point_data[i] = -10;
    conserv_in_cube_point_data[i] = -10;

    patch_in_reg2d_point_data[i] = -10;
    patch_in_unstruct_point_data[i] = -10;
    patch_in_cube_point_data[i] = -10;

    hcsbb_in_reg2d_point_data[i] = -10;
    hcsbb_in_unstruct_point_data[i] = -10;
    hcsbb_in_cube_point_data[i] = -10;

    conserv_2nd_in_reg2d_point_data[i] = -10;
    conserv_2nd_in_unstruct_point_data[i] = -10;
    conserv_2nd_in_cube_point_data[i] = -10;
  }

  for (unsigned i = 0; i < nbr_vertices; ++i) {
    avg_in_reg2d_point_data[i] = -10;
    avg_in_unstruct_point_data[i] = -10;
    avg_in_cube_point_data[i] = -10;
  }

  double * cell_out_point_data = malloc(nbr_cells * sizeof(*cell_out_point_data));
  double * corner_out_point_data = malloc(nbr_vertices * sizeof(*corner_out_point_data));

  int err;
  int info;

  int cell_to_vertex_offset = 0;

  for (int i = 0; i < nbr_cells; ++i) {

    double middle_point[3] = {0, 0, 0};

    for (int j = 0; j < num_vertices_per_cell[i]; ++j) {

      double curr_point[3];

      LLtoXYZ_deg(x_vertices[cell_to_vertex[cell_to_vertex_offset + j]],
                  y_vertices[cell_to_vertex[cell_to_vertex_offset + j]],
                  curr_point);

      middle_point[0] += curr_point[0];
      middle_point[1] += curr_point[1];
      middle_point[2] += curr_point[2];
    }

    double scale = 1.0 / sqrt(middle_point[0] * middle_point[0] +
                              middle_point[1] * middle_point[1] +
                              middle_point[2] * middle_point[2]);

    middle_point[0] *= scale;
    middle_point[1] *= scale;
    middle_point[2] *= scale;

    struct point point;

    XYZtoLL(middle_point, &point.lon, &point.lat);

    cell_to_vertex_offset += num_vertices_per_cell[i];

    cell_out_point_data[i] = sin(point.lon * 2) *
                             cos(point.lat * 3);
  }

  for (int i = 0; i < nbr_vertices; ++i) {

    corner_out_point_data[i] = sin(x_points[i] * 2 * rad) *
                               cos(y_points[i] * 3 * rad);
  }

  MPI_Barrier(MPI_COMM_WORLD);

  tic=MPI_Wtime();

  {
    double *point_set_data[1];
    double **domain_data[1] = {point_set_data};
    double ***collection_data[1] = {domain_data};

    point_set_data[0] = cell_out_point_data;
    yac_cput(field_ids[2], 1, collection_data, &info, &err);
    point_set_data[0] = corner_out_point_data;
    yac_cput(field_ids[6], 1, collection_data, &info, &err);
    point_set_data[0] = cell_out_point_data;
    yac_cput(field_ids[10], 1, collection_data, &info, &err);
    point_set_data[0] = cell_out_point_data;
    yac_cput(field_ids[14], 1, collection_data, &info, &err);
    point_set_data[0] = cell_out_point_data;
    yac_cput(field_ids[18], 1, collection_data, &info, &err);
  }

  {
    double *domain_data[1];
    double **collection_data[1] = {domain_data};

    domain_data[0] = conserv_in_reg2d_point_data;
    yac_cget(field_ids[0], 1, collection_data, &info, &err);
    domain_data[0] = conserv_in_unstruct_point_data;
    yac_cget(field_ids[1], 1, collection_data, &info, &err);
    domain_data[0] = conserv_in_cube_point_data;
    yac_cget(field_ids[3], 1, collection_data, &info, &err);

    domain_data[0] = avg_in_reg2d_point_data;
    yac_cget(field_ids[4], 1, collection_data, &info, &err);
    domain_data[0] = avg_in_unstruct_point_data;
    yac_cget(field_ids[5], 1, collection_data, &info, &err);
    domain_data[0] = avg_in_cube_point_data;
    yac_cget(field_ids[7], 1, collection_data, &info, &err);

    domain_data[0] = patch_in_reg2d_point_data;
    yac_cget(field_ids[8], 1, collection_data, &info, &err);
    domain_data[0] = patch_in_unstruct_point_data;
    yac_cget(field_ids[9], 1, collection_data, &info, &err);
    domain_data[0] = patch_in_cube_point_data;
    yac_cget(field_ids[11], 1, collection_data, &info, &err);

    domain_data[0] = hcsbb_in_reg2d_point_data;
    yac_cget(field_ids[12], 1, collection_data, &info, &err);
    domain_data[0] = hcsbb_in_unstruct_point_data;
    yac_cget(field_ids[13], 1, collection_data, &info, &err);
    domain_data[0] = hcsbb_in_cube_point_data;
    yac_cget(field_ids[15], 1, collection_data, &info, &err);

    domain_data[0] = conserv_2nd_in_reg2d_point_data;
    yac_cget(field_ids[16], 1, collection_data, &info, &err);
    domain_data[0] = conserv_2nd_in_unstruct_point_data;
    yac_cget(field_ids[17], 1, collection_data, &info, &err);
    domain_data[0] = conserv_2nd_in_cube_point_data;
    yac_cget(field_ids[19], 1, collection_data, &info, &err);
  }

  toc=MPI_Wtime();
  time = toc-tic;
  printf ("ICON_unstruct2: Time for ping-pong %f\n", time );

  //----------------------------------------------------------
  // write field to vtk output file
  //----------------------------------------------------------

  char vtk_filename[32];

  sprintf(vtk_filename, "unstruct_2_out_%d.vtk", rank);

  double point_data[nbr_vertices][3];
  for (int i = 0; i < nbr_vertices; ++i) {
   LLtoXYZ_deg(x_vertices[i], y_vertices[i], point_data[i]);
  }

  VTK_FILE *vtk_file = vtk_open(vtk_filename, "unstruct_2_out");
  vtk_write_point_data(vtk_file, (double *)point_data, nbr_vertices);
  vtk_write_cell_data(vtk_file, (unsigned *)cell_to_vertex,
                      (unsigned*)num_vertices_per_cell, nbr_cells);
  vtk_write_point_scalars_int(vtk_file, global_corner_id_rank, nbr_vertices,
                              "vertex_is_on_rank");
  vtk_write_point_scalars_int(vtk_file, global_corner_id, nbr_vertices,
                              "global_corner_id");
  vtk_write_cell_scalars_int(vtk_file, global_cell_id_rank, nbr_cells,
                             "cell_is_on_rank");
  vtk_write_cell_scalars_int(vtk_file, global_cell_id, nbr_cells,
                             "global_cell_id");

  vtk_write_cell_scalars_double(vtk_file, conserv_in_reg2d_point_data, nbr_cells,
                                "conserv_in_reg2d");
  vtk_write_cell_scalars_double(vtk_file, conserv_in_unstruct_point_data, nbr_cells,
                                "conserv_in_unstruct");
  vtk_write_cell_scalars_double(vtk_file, conserv_in_cube_point_data, nbr_cells,
                                "conserv_in_cube");

  vtk_write_point_scalars_double(vtk_file, avg_in_reg2d_point_data, nbr_vertices,
                                 "avg_in_reg2d");
  vtk_write_point_scalars_double(vtk_file, avg_in_unstruct_point_data, nbr_vertices,
                                 "avg_in_unstruct");
  vtk_write_point_scalars_double(vtk_file, avg_in_cube_point_data, nbr_vertices,
                                 "avg_in_cube");

  vtk_write_cell_scalars_double(vtk_file, patch_in_reg2d_point_data, nbr_cells,
                                "patch_in_reg2d");
  vtk_write_cell_scalars_double(vtk_file, patch_in_unstruct_point_data, nbr_cells,
                                "patch_in_unstruct");
  vtk_write_cell_scalars_double(vtk_file, patch_in_cube_point_data, nbr_cells,
                                "patch_in_cube");

  vtk_write_cell_scalars_double(vtk_file, hcsbb_in_reg2d_point_data, nbr_cells,
                                "hcsbb_in_reg2d");
  vtk_write_cell_scalars_double(vtk_file, hcsbb_in_unstruct_point_data, nbr_cells,
                                "hcsbb_in_unstruct");
  vtk_write_cell_scalars_double(vtk_file, hcsbb_in_cube_point_data, nbr_cells,
                                "hcsbb_in_cube");

  vtk_write_cell_scalars_double(vtk_file, conserv_2nd_in_reg2d_point_data, nbr_cells,
                                "2nd_conserv_in_reg2d");
  vtk_write_cell_scalars_double(vtk_file, conserv_2nd_in_unstruct_point_data, nbr_cells,
                                "2nd_conserv_in_unstruct");
  vtk_write_cell_scalars_double(vtk_file, conserv_2nd_in_cube_point_data, nbr_cells,
                                "2nd_conserv_in_cube");

  vtk_write_point_scalars_double(vtk_file, corner_out_point_data, nbr_vertices,
                                 "corner_out");
  vtk_write_cell_scalars_double(vtk_file, cell_out_point_data, nbr_cells, "cell_out");
  vtk_close(vtk_file);

  yac_cfinalize();

  MPI_Finalize();

  free(conserv_in_reg2d_point_data);
  free(conserv_in_unstruct_point_data);
  free(conserv_in_cube_point_data);
  free(avg_in_reg2d_point_data);
  free(avg_in_unstruct_point_data);
  free(avg_in_cube_point_data);
  free(patch_in_reg2d_point_data);
  free(patch_in_unstruct_point_data);
  free(patch_in_cube_point_data);
  free(hcsbb_in_reg2d_point_data);
  free(hcsbb_in_unstruct_point_data);
  free(hcsbb_in_cube_point_data);
  free(conserv_2nd_in_reg2d_point_data);
  free(conserv_2nd_in_unstruct_point_data);
  free(conserv_2nd_in_cube_point_data);
  free(corner_out_point_data);
  free(cell_out_point_data);

  return EXIT_SUCCESS;

#else

  fprintf(stderr, "ERROR: ICON_toy MPIOM requires XML2\n");

  return EXIT_FAILURE;

#endif // USE_XML2
}

void read_part_mpiom_grid_information(const char * filename, int * nbr_vertices,
                                      int * nbr_cells, int ** num_vertices_per_cell,
                                      int ** cell_to_vertex, double ** x_vertices,
                                      double ** y_vertices, double ** x_cells,
                                      double ** y_cells, int ** global_cell_id,
                                      int ** cell_mask,
                                      int ** global_cell_id_rank, int ** global_corner_id,
                                      int ** global_corner_id_rank, int rank, int size) {

  // read the global grid
  read_mpiom_grid_information(filename, nbr_vertices, nbr_cells,
                              num_vertices_per_cell, cell_to_vertex,
                              x_vertices, y_vertices, x_cells, y_cells, cell_mask);

  // determine local rank
  int num_cells_per_process = (*nbr_cells + size - 1)/size;
  int local_start = rank * num_cells_per_process;
  int num_local_cells = MIN(num_cells_per_process,
                            *nbr_cells - local_start);

  // mask for required vertices and cells
  int * required_vertices = calloc(*nbr_vertices, sizeof(*required_vertices));
  int * required_cells = calloc(*nbr_cells, sizeof(*required_cells));

  int offset = 0;
  for (int i = 0; i < local_start; ++i)
    offset += (*num_vertices_per_cell)[i];

  // mark all local cells and their vertices as required
  for (int i = local_start; i < local_start + num_local_cells; ++i) {

    required_cells[i] = 1;
    for (int j = 0; j < (*num_vertices_per_cell)[i]; ++j)
      required_vertices[(*cell_to_vertex)[offset+j]] = 1;

    offset += (*num_vertices_per_cell)[i];
  }

  // mask for halo cells
  int * cell_is_on_rank = malloc(*nbr_cells * sizeof(*cell_is_on_rank));

  // mark all halo cells as required and generate cell_is_on_rank
  offset = 0;
  for (int i = 0; i < *nbr_cells; ++i) {

    if (!required_cells[i]) {

      for (int j = 0; j < (*num_vertices_per_cell)[i]; ++j) {

        if (required_vertices[(*cell_to_vertex)[offset+j]]) {

          required_cells[i] = 1;
          cell_is_on_rank[i] = i / num_cells_per_process;
          break;
        }
      }

    } else {
      cell_is_on_rank[i] = -1;
    }

    offset += (*num_vertices_per_cell)[i];
  }

  // mask for halo vertices
  int * vertex_is_on_rank = malloc(*nbr_vertices * sizeof(*vertex_is_on_rank));

  // mark all halo vertices as required and generate vertex_is_on_rank
  offset = 0;
  for (int i = 0; i < *nbr_vertices; ++i)
    if (required_vertices[i])
      vertex_is_on_rank[i] = -1;
  for (int i = 0; i < *nbr_cells; ++i) {

    if (required_cells[i] && cell_is_on_rank[i] != -1) {

      for (int j = 0; j < (*num_vertices_per_cell)[i]; ++j) {

        if (!required_vertices[(*cell_to_vertex)[offset+j]]) {

          required_vertices[(*cell_to_vertex)[offset+j]] = 1;
          vertex_is_on_rank[(*cell_to_vertex)[offset+j]] = cell_is_on_rank[i];
        }
      }
    }

    offset += (*num_vertices_per_cell)[i];
  }

  // count the number of cells and vertices
  int part_num_vertices = 0;
  int part_num_cells = 0;
  for (int i = 0; i < *nbr_vertices; ++i)
    if (required_vertices[i])
      part_num_vertices++;
  for (int i = 0; i < *nbr_cells; ++i)
    if(required_cells[i])
      part_num_cells++;

  *global_cell_id = malloc(part_num_cells * sizeof(**global_cell_id));
  *global_cell_id_rank = malloc(part_num_cells * sizeof(**global_cell_id_rank));
  *global_corner_id = malloc(part_num_vertices * sizeof(**global_corner_id));
  *global_corner_id_rank = malloc(part_num_vertices * sizeof(**global_corner_id_rank));

  // generate final vertex data
  part_num_vertices = 0;
  int * global_to_local_vertex = malloc(*nbr_vertices * sizeof(*global_to_local_vertex));
  for (int i = 0; i < *nbr_vertices; ++i) {

    if (required_vertices[i]) {

      (*global_corner_id)[part_num_vertices] = i;
      (*global_corner_id_rank)[part_num_vertices] = vertex_is_on_rank[i];
      (*x_vertices)[part_num_vertices] = (*x_vertices)[i];
      (*y_vertices)[part_num_vertices] = (*y_vertices)[i];
      global_to_local_vertex[i] = part_num_vertices;
      part_num_vertices++;
    }
  }

  *x_vertices = realloc(*x_vertices, part_num_vertices * sizeof(**x_vertices));
  *y_vertices = realloc(*y_vertices, part_num_vertices * sizeof(**y_vertices));
  free(vertex_is_on_rank);
  *nbr_vertices = part_num_vertices;
  free(required_vertices);

  // generate final cell data
  int num_cell_vertex_dependencies = 0;
  part_num_cells = 0;
  offset = 0;
  for (int i = 0; i < *nbr_cells; ++i) {

    if (required_cells[i]) {

      (*global_cell_id)[part_num_cells] = i;
      (*global_cell_id_rank)[part_num_cells] = cell_is_on_rank[i];
      (*x_cells)[part_num_cells] = (*x_cells)[i];
      (*y_cells)[part_num_cells] = (*y_cells)[i];

      (*cell_mask)[part_num_cells] = (*cell_mask)[i];

      for (int j = 0; j < (*num_vertices_per_cell)[i]; ++j)
        (*cell_to_vertex)[num_cell_vertex_dependencies++] =
          global_to_local_vertex[(*cell_to_vertex)[offset+j]];

      (*num_vertices_per_cell)[part_num_cells] = (*num_vertices_per_cell)[i];

      part_num_cells++;
    }

    offset += (*num_vertices_per_cell)[i];
  }

  *x_cells = realloc(*x_cells, part_num_cells * sizeof(**x_cells));
  *y_cells = realloc(*y_cells, part_num_cells * sizeof(**y_cells));

  *cell_mask = realloc(*cell_mask, part_num_cells * sizeof(**cell_mask));

  *num_vertices_per_cell = realloc(*num_vertices_per_cell, part_num_cells *
                                   sizeof(**num_vertices_per_cell));
  *cell_to_vertex = realloc(*cell_to_vertex, num_cell_vertex_dependencies *
                            sizeof(**cell_to_vertex));
  free(cell_is_on_rank);
  *nbr_cells = part_num_cells;
  free(required_cells);
  free(global_to_local_vertex);
}

void compute_reg2d_decomp(int num_points[2], int total_num_procs, int * num_procs) {

  int flag = num_points[0] > num_points[1];
  float ratio = (flag)?((float)(num_points[0]) / (float)(num_points[1])) :
                ((float)(num_points[1]) / (float)(num_points[1]));

  int prev_num_procs[2];
  float curr_proc_ratio, prev_proc_ratio;

  prev_num_procs[!flag] = total_num_procs;
  prev_num_procs[flag] = 1;

  prev_proc_ratio = total_num_procs;
  curr_proc_ratio = total_num_procs;

  for (int i = total_num_procs-1; i > 0; --i) {

    if (total_num_procs%i == 0) {

      curr_proc_ratio = (float)(i) / (float)(total_num_procs/i);

      if (fabs(ratio - curr_proc_ratio) < fabs(ratio - prev_proc_ratio)) {
        prev_num_procs[!flag] = i;
        prev_num_procs[flag] = total_num_procs/i;
        prev_proc_ratio = curr_proc_ratio;
      }
    }
  }

  num_procs[0] = prev_num_procs[0];
  num_procs[1] = prev_num_procs[1];
}

#else
#include <stdlib.h>
#include <stdio.h>
int main () {
  printf ("Examples requires compiling with MPI and NetCDF.\n");
  return EXIT_FAILURE;
}
#endif
