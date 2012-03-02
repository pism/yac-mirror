#include <malloc.h>
#include <stdlib.h>
#include <stdio.h>
#include <netcdf.h>
#include <math.h>

#include "grid.h"
#include "grid_unstruct.h"
#include "dep_list.h"

static void open_icon_file    ( int *ncid, const char *filename);

static void close_icon_file   ( int ncid );

static void get_icon_centers  ( int ncid,
                                int *cell_type,    // data type for cell coordinates
                                void **cell_lon,   // longitude of cell coordinates
                                void **cell_lat,   // latitude of cell coordinates
                                int  **cell_idx,   // indices of cell coordinates
                                size_t **nbr_cells );

static void get_icon_vertices ( int ncid,
                                int *vertex_type,  // data type for vertex coordinates
                                void **vertex_lon, // longitude of vertex coordinates
                                void **vertex_lat, // latitude of vertex coordinates
                                int  **vertex_idx, // indices of vertex coordinates
                                size_t **nbr_vertices );

static void get_icon_connect  ( int ncid,
                                int **vertex_of_cell,
                                size_t **dimlen );

static void handle_error(int status);

void read_icon_grid(struct grid * icon_grid, char * filename) {

   int ncid;

   size_t *dimlen;
   size_t *nbr_cells;
   size_t *nbr_vertices;

   void *vertex_lon;
   void *vertex_lat;
   int *vertex_idx;
   int vertex_type;

   void *center_lon;
   void *center_lat;
   int *cell_idx;
   int center_type;

   int *vertex_of_cell;

   /* Open file */

   open_icon_file ( &ncid, filename );

   /* Get center longitudes and latitudes */

   get_icon_centers ( ncid, &center_type, &center_lon, &center_lat, &cell_idx, &nbr_cells);

   free(center_lon);
   free(center_lat);
   free(cell_idx);
   free(nbr_cells);

   /* Get vertex longitudes and latitudes of cells */

   get_icon_vertices ( ncid, &vertex_type, &vertex_lon, &vertex_lat, &vertex_idx, &nbr_vertices );

   free(vertex_idx);

   /* Get relations between vertices and cells */
  
   get_icon_connect ( ncid, &vertex_of_cell, &dimlen);

   close_icon_file ( ncid );

   //-------------------------------------------------------------------------//

   unsigned num_cells;

   num_cells = dimlen[1];

   unsigned * num_corners_per_cell;

   unsigned i;

   num_corners_per_cell = malloc(num_cells * sizeof(*num_corners_per_cell));
   for (i = 0; i < num_cells; num_corners_per_cell[i++] = 3);

   unsigned * cell_vertex_dependencies; // unfortunatly the data is already available but in fortran order

   cell_vertex_dependencies = malloc(num_cells * 3 * sizeof(*cell_vertex_dependencies));

   for (i = 0; i < num_cells; ++i) {

      cell_vertex_dependencies[3*i+0] = vertex_of_cell[i+0*dimlen[1]] - 1;
      cell_vertex_dependencies[3*i+1] = vertex_of_cell[i+1*dimlen[1]] - 1;
      cell_vertex_dependencies[3*i+2] = vertex_of_cell[i+2*dimlen[1]] - 1;
   }

   free(dimlen);
   free(vertex_of_cell);

   struct dep_list cell_to_vertex;

   set_dependencies(&cell_to_vertex, num_cells, num_corners_per_cell,
                    cell_vertex_dependencies);

   init_unstruct_grid(icon_grid, vertex_lon, vertex_lat, *nbr_vertices, cell_to_vertex);

   free(nbr_vertices);
}

static void open_icon_file (int *ncid, const char *filename) {

  int id, status;

  /* open netCDF dataset */

  status = nc_open(filename, NC_NOWRITE, &id);
  if (status != NC_NOERR) handle_error(status);

  *ncid = id;

}

/* ---------------------------------------------------------------- */

static void close_icon_file (int ncid) {

   int status;

  /* close netCDF dataset */

  status = nc_close(ncid);
  if (status != NC_NOERR) handle_error(status);
}

/* ---------------------------------------------------------------- */

static void get_icon_centers (int ncid,
                              int *center_type,
                              void **center_lon,
                              void **center_lat,
                              int  **cell_idx,
                              size_t **nbr_cells ) {

  int glon_id, glat_id, idx_id, status;
  nc_type glon_type, glat_type;

  int glon_ndims;                     // number of dimensions in file
  int glat_ndims;

  int glon_dimids[NC_MAX_VAR_DIMS];   // dimension NetCDF IDs
  int glat_dimids[NC_MAX_VAR_DIMS];

  int nbr_atts;                     // number of attributes

  status = nc_inq_varid (ncid, "clon", &glon_id);
  if (status != NC_NOERR) handle_error(status);

  status = nc_inq_varid (ncid, "clat", &glat_id);
  if (status != NC_NOERR) handle_error(status);

  status = nc_inq_varid (ncid, "cell_index", &idx_id);
  if (status != NC_NOERR) handle_error(status);

  status = nc_inq_var (ncid, glon_id, 0, &glon_type, &glon_ndims, glon_dimids, &nbr_atts);
  if (status != NC_NOERR) handle_error(status);

  status = nc_inq_var (ncid, glat_id, 0, &glat_type, &glat_ndims, glat_dimids, &nbr_atts);
  if (status != NC_NOERR) handle_error(status);

  /* Allocate memory to read in coordinates */

  if ( glon_type != glat_type ) {
    exit(EXIT_FAILURE);
  }

  if ( glon_ndims != glat_ndims ) {
    exit(EXIT_FAILURE);
  }

  /* get size of arrays */

  size_t dimlen_lat;                  // dimension size for latitude
  size_t dimlen_lon[NC_MAX_VAR_DIMS]; // dimension size for longitude
  int i;

  for ( i = 0; i < glon_ndims; i++ ) {
    status = nc_inq_dimlen(ncid, glon_dimids[i], &dimlen_lon[i]);
    if (status != NC_NOERR) handle_error(status);
  }

  for ( i = 0; i < glat_ndims; i++ ) {

    status = nc_inq_dimlen(ncid, glat_dimids[i], &dimlen_lat);
    if (status != NC_NOERR) handle_error(status);

    if ( dimlen_lat != dimlen_lon[i]) {
      exit(EXIT_FAILURE);
    }

  }

  /* read center coordinates and convert radians into degrees */

  size_t *start;
  size_t *count;

  start = ( size_t * ) malloc ( glon_ndims * sizeof (size_t) );
  count = ( size_t * ) malloc ( glon_ndims * sizeof (size_t) );

  *nbr_cells = ( size_t * ) malloc ( glon_ndims * sizeof (size_t) );

  int length = 1;

  for ( i = 0; i < glon_ndims; i++ ) {

    start[i] = 0;

    status = nc_inq_dimlen(ncid, glon_dimids[i], &count[i]);
    if (status != NC_NOERR) handle_error(status);

    length = length * count[i];
    (*nbr_cells)[i] = count[i];

  }

  *cell_idx = ( int * ) malloc ( length * sizeof ( int   ) );

  switch(glon_type) {

  case NC_FLOAT:

    *center_lon = malloc ( length * sizeof ( float ) );
    *center_lat = malloc ( length * sizeof ( float ) );

    status = nc_get_vara (ncid, glon_id, start, count, *center_lon);
    if (status != NC_NOERR) handle_error(status);

    status = nc_get_vara (ncid, glat_id, start, count, *center_lat);
    if (status != NC_NOERR) handle_error(status);

    for ( i = 0; i < length; i++ ) {
      ((float*)*center_lon)[i] = ((float*)*center_lon)[i] * 180.0 / M_PI;
      ((float*)*center_lat)[i] = ((float*)*center_lat)[i] * 180.0 / M_PI;
    }

    break;

  case NC_DOUBLE:

    *center_lon = malloc ( length * sizeof ( double ) );
    *center_lat = malloc ( length * sizeof ( double ) );

    status = nc_get_vara (ncid, glon_id, start, count, *center_lon);
    if (status != NC_NOERR) handle_error(status);

    status = nc_get_vara (ncid, glat_id, start, count, *center_lat);
    if (status != NC_NOERR) handle_error(status);

    for ( i = 0; i < length; i++ ) {
      ((double*)*center_lon)[i] = ((double*)*center_lon)[i] * 180.0 / M_PI;
      ((double*)*center_lat)[i] = ((double*)*center_lat)[i] * 180.0 / M_PI;
    }

    break;

  default:

    exit(EXIT_FAILURE);

  }

  status = nc_get_vara_int (ncid, idx_id, start, count, (*cell_idx));
  if (status != NC_NOERR) handle_error(status);

  free (start);
  free (count);

}

/* ---------------------------------------------------------------- */

static void get_icon_vertices ( int ncid,
                                int *vertex_type,
                                void **vertex_lon,
                                void **vertex_lat,
                                int  **vertex_idx,
                                size_t **dimlen ) {

  int status;

  int glat_id;                        // Various NetCDF IDs
  int glon_id;
  int idx_id;

  int glon_ndims;                     // number of dimensions in file
  int glat_ndims;

  int glon_dimids[NC_MAX_VAR_DIMS];   // dimension NetCDF IDs
  int glat_dimids[NC_MAX_VAR_DIMS];

  nc_type glon_type;                  // variable type
  nc_type glat_type;

  int nbr_atts;                     // number of attributes

  status = nc_inq_varid (ncid, "vlon", &glon_id);
  if (status != NC_NOERR) handle_error(status);

  status = nc_inq_varid (ncid, "vlat", &glat_id);
  if (status != NC_NOERR) handle_error(status);

  status = nc_inq_varid (ncid, "vertex_index", &idx_id);
  if (status != NC_NOERR) handle_error(status);

  status = nc_inq_var (ncid, glon_id, 0, &glon_type, &glon_ndims, glon_dimids, &nbr_atts);
  if (status != NC_NOERR) handle_error(status);

  status = nc_inq_var (ncid, glat_id, 0, &glat_type, &glat_ndims, glat_dimids, &nbr_atts);
  if (status != NC_NOERR) handle_error(status);

  /* Allocate memory to read in coordinates */

  if ( glon_type != glat_type ) {
    exit(EXIT_FAILURE);
  }

  if ( glon_ndims != glat_ndims ) {
    exit(EXIT_FAILURE);
  }

  /* get size of arrays */

  size_t dimlen_lat;                  // dimension size for latitude
  size_t dimlen_lon[NC_MAX_VAR_DIMS]; // dimension size for longitude

  int i;

  for ( i = 0; i < glon_ndims; i++ ) {
    status = nc_inq_dimlen(ncid, glon_dimids[i], &dimlen_lon[i]);
    if (status != NC_NOERR) handle_error(status);
  }

  for ( i = 0; i < glat_ndims; i++ ) {
    status = nc_inq_dimlen(ncid, glat_dimids[i], &dimlen_lat);
    if (status != NC_NOERR) handle_error(status);
  }

  /* read center coordinates and convert radians into degrees */

  size_t *start;
  size_t *count;

  start =  ( size_t * ) malloc ( glon_ndims * sizeof (size_t) );
  count =  ( size_t * ) malloc ( glon_ndims * sizeof (size_t) );

  *dimlen = ( size_t * ) malloc ( glon_ndims * sizeof (size_t) );

  int length = 1;

  for ( i = 0; i < glon_ndims; i++ ) {

    start[i] = 0;

    status = nc_inq_dimlen(ncid, glon_dimids[i], &count[i]);
    if (status != NC_NOERR) handle_error(status);

    length = length * count[i];
    (*dimlen)[i] = count[i];

  }

  *vertex_idx = ( int * ) malloc ( length * sizeof ( int   ) );

  switch(glon_type) {

  case NC_FLOAT:

    *vertex_lon = (float * ) malloc ( length * sizeof ( float ) );
    *vertex_lat = (float * ) malloc ( length * sizeof ( float ) );

    status = nc_get_vara (ncid, glon_id, start, count, (*vertex_lon));
    if (status != NC_NOERR) handle_error(status);

    status = nc_get_vara (ncid, glat_id, start, count, (*vertex_lat));
    if (status != NC_NOERR) handle_error(status);

    for ( i = 0; i < length; i++ ) {
      ((float*)*vertex_lon)[i] = ((float*)*vertex_lon)[i] * 180.0 / M_PI;
      ((float*)*vertex_lat)[i] = ((float*)*vertex_lat)[i] * 180.0 / M_PI;
    }

    break;

  case NC_DOUBLE:

    *vertex_lon = (double * ) malloc ( length * sizeof ( double ) );
    *vertex_lat = (double * ) malloc ( length * sizeof ( double ) );

    status = nc_get_vara_double (ncid, glon_id, start, count, (*vertex_lon));
    if (status != NC_NOERR) handle_error(status);

    status = nc_get_vara_double (ncid, glat_id, start, count, (*vertex_lat));
    if (status != NC_NOERR) handle_error(status);

    for ( i = 0; i < length; i++ ) {
      ((double*)*vertex_lon)[i] = ((double*)*vertex_lon)[i] * 180.0 / M_PI;
      ((double*)*vertex_lat)[i] = ((double*)*vertex_lat)[i] * 180.0 / M_PI;
    }

    break;

  default:

    exit(EXIT_FAILURE);

  }

  status = nc_get_vara_int (ncid, idx_id, start, count, (*vertex_idx));
  if (status != NC_NOERR) handle_error(status);

  *vertex_type = glon_type;

  free (start);
  free (count);

}

/* ---------------------------------------------------------------- */

static void get_icon_connect ( int ncid, int **vertex_of_cell, size_t **dimlen ) {

  int status;
  
  int conn_id;
  int conn_ndims;
  int conn_dimids[NC_MAX_VAR_DIMS];
  nc_type conn_type;

  int nbr_atts;                     // number of attributes

  status = nc_inq_varid (ncid, "vertex_of_cell", &conn_id);
  if (status != NC_NOERR) handle_error(status);

  status = nc_inq_var (ncid, conn_id, 0, &conn_type, &conn_ndims, conn_dimids, &nbr_atts);
  if (status != NC_NOERR) handle_error(status);

  /* get size of arrays */

  size_t *start;
  size_t *count;

  start = ( size_t * ) malloc ( conn_ndims * sizeof (size_t) );
  count = ( size_t * ) malloc ( conn_ndims * sizeof (size_t) );

  *dimlen = ( size_t * ) malloc ( conn_ndims * sizeof (size_t) );

  int length = 1;

  unsigned i;

  for ( i = 0; i < conn_ndims; i++ ) {

    start[i] = 0;

    status = nc_inq_dimlen(ncid, conn_dimids[i], &count[i]);
    if (status != NC_NOERR) handle_error(status);

    length = length * count[i];
    (*dimlen)[i] = count[i];

  }

  /* read connectivity */

  *vertex_of_cell = ( int *) malloc ( length * sizeof ( int ) );

  status = nc_get_vara_int(ncid, conn_id, start, count, (*vertex_of_cell));
  if (status != NC_NOERR) handle_error(status);

  free (start);
  free (count);

}

/* ---------------------------------------------------------------- */

static void handle_error(int status)
{
  const char *err_string;
  err_string = nc_strerror(status);
  printf ( "%s \n", err_string );
  if (status != NC_NOERR) {
    exit(EXIT_FAILURE);
  }
}
