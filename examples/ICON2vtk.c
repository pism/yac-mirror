#include <stdlib.h>
#include <stdio.h>
#include <malloc.h>
#include <math.h>
#include <string.h>

#include "grid.h"
#include "read_icon_grid.h"
#include "read_icon_data.h"
#include "read_fortran_data.h"
#include "vtk_output.h"

/* ---------------------------------------------------------------- */

struct userInput {
  char gridFileName[128];
  char dataFileName[128];
  char fieldName[128];
  int  level;
  int  startIdx;
  int  endIdx;
};

static void open_vtk_output_file       ( char * filename, FILE **fileId );

static void init_vtk_output_file       ( struct grid grid, FILE * fileId );

static void close_vtk_output_file      ( FILE * fileId );

static void write_vtk_restart          ( struct grid grid, struct userInput userInput );

static void write_vtk_field            ( struct grid grid, struct userInput userInput );

static void get_grid_cell_data         ( struct grid grid, unsigned * cell_data ) ;

static void get_grid_xyz_coordinates   ( struct grid grid, double * vertices );

/* ---------------------------------------------------------------- */

int main() {

  struct userInput userInput;

  struct grid icon_grid;
  int err = -1;

  printf ("Enter ICON grid file: ");
  if ( scanf("%s",userInput.gridFileName) != 1 ) printf("failed to read name of grid file.\n");

  read_icon_grid( &icon_grid, userInput.gridFileName );

  printf ("Enter data file base name <basename>_????.nc or restart_cpl : ");
  if ( scanf("%s",userInput.dataFileName) != 1 ) printf("failed to read basename.\n");
  
  if ( strcmp (userInput.dataFileName,"restart_cpl") == 0 ) {
    write_vtk_restart (icon_grid, userInput);
  }
  else {

    printf ("Enter start index: ");
    if ( scanf ("%d", &userInput.startIdx) != 1 ) printf("failed to read start index.\n");

    printf ("Enter end index: ");
    if ( scanf ("%d", &userInput.endIdx) != 1 ) printf("failed to read end index.\n");

    printf ("Enter field name: ");
    if ( scanf ("%s", userInput.fieldName) != 1 ) printf("failed to read field name.\n");

    printf ("Enter level: ");
    if ( scanf ("%d", &userInput.level) != 1 ) printf("failed to read level. \n");

    write_vtk_field   (icon_grid, userInput);
  }
  err = 0;

  return err;
}

/* ---------------------------------------------------------------- */

static void open_vtk_output_file( char * filename, FILE **file ) {
  *file = fopen(filename, "w+");
}

static void close_vtk_output_file( FILE *file ) {
  fclose(file);
}

static void init_vtk_output_file(struct grid grid, FILE * file) {

   vtk_write_header( file, "ICON data" );

   //--------------------------------------
   // generate vertex data for the vtk file
   //--------------------------------------

   unsigned num_corners;
   num_corners = get_num_grid_corners(grid);

   double * vertices;

   vertices = malloc( 3 * num_corners * sizeof(*vertices));

   // get corners converted into cartesian coordinates

   get_grid_xyz_coordinates(grid, vertices);

   // write cartesian coordinates to vtk file

   vtk_write_point_data( file, vertices, num_corners );

   free (vertices);

   //-----------------------------------------------------
   // generate vertices and connectivity for the vtk file
   //-----------------------------------------------------

   unsigned * num_vertices_per_cell;
   unsigned * cell_data;

   unsigned num_grid_cells;

   num_grid_cells = get_num_grid_cells(grid);

   num_vertices_per_cell = malloc(num_grid_cells * sizeof(*num_vertices_per_cell));

   unsigned i, total_num_cell_vertices;

   // get the number of vertices per grid cell

   for (i = 0; i < num_grid_cells; ++i)
      num_vertices_per_cell[i] = get_num_cell_corners(grid, i);

   // count the total number of cell vertices

   total_num_cell_vertices = 0;
   for (i = 0; i < num_grid_cells; ++i)
      total_num_cell_vertices += num_vertices_per_cell[i];

   cell_data = malloc(total_num_cell_vertices * sizeof(*cell_data));

   // get the vertex coordinates of the grid converted into cartesian coordinates

   get_grid_cell_data(grid, cell_data);

   vtk_write_cell_data(file, cell_data, num_vertices_per_cell, num_grid_cells );

   free (num_vertices_per_cell);
   free (cell_data);
}


/* Read in, convert and write out self-made ICON
   coupling restart fields from Fortran binary files
   ------------------------------------------------- */

static void write_vtk_restart ( struct grid grid, struct userInput userInput ) {

  FILE *vtkFile;
  FILE *inputFile;
  unsigned i, j;

  char fieldName_template[132];
  char fieldName[132];

  char * filename;
  unsigned num_cells;

  struct fieldMetadata fieldInfo;

  double * cell_data;

  num_cells = get_num_grid_cells(grid);

  filename          = calloc((strlen(userInput.dataFileName) + 4), sizeof(char));

  strcpy(filename, userInput.dataFileName);
  strcat(filename, ".vtk");

  strcpy(fieldName_template, "restart_%d");

  if ((inputFile=fopen(userInput.dataFileName, "r")) == NULL) {
    printf("Cannot open file.\n");
    exit(1);
  }

  open_vtk_output_file ( filename, &vtkFile );
  init_vtk_output_file ( grid, vtkFile );

  int nbrCouplingFields = 3;

  for ( i = 0; i < nbrCouplingFields; ++i ) {

    read_fortran_dimensions ( inputFile, &fieldInfo, num_cells );

    cell_data = malloc ( fieldInfo.nbrHorPoints * fieldInfo.nbrBundles * sizeof(*cell_data ) );

    read_fortran_data ( cell_data, fieldInfo, inputFile );

    /* ... normalize accumulated fields */

    if ( fieldInfo.accumulatedSteps > 1 ) {
      for ( j = 0; j < fieldInfo.nbrHorPoints * fieldInfo.nbrBundles; j++ ) {
	cell_data[j] = cell_data[j] / (double) fieldInfo.accumulatedSteps;
      }
    }

    /* ... convert fields to vtk format */

    for ( j = 0; j < fieldInfo.nbrBundles; j++ ) {
      if ( fieldInfo.nbrBundles > 1 ) printf ("bundle nr %i \n", j+1);
      sprintf ( fieldName, fieldName_template, i+j );
      vtk_write_scalars_double ( vtkFile, cell_data+j*fieldInfo.nbrHorPoints, 
                                    fieldInfo.nbrHorPoints, fieldName );
    }
    free(cell_data);
  }

  /* ... close files */

  close_vtk_output_file ( vtkFile );
  fclose(inputFile);

  /* free memory */

  free(filename);
}


/* Read in, convert and write out fields from ICON NetCDf output files
   ------------------------------------------------------------------- */

static void write_vtk_field ( struct grid grid, struct userInput userInput) {

  FILE *vtkFile;
  int iconFile;

  int fileNumber;
  int timeStep;
  int processedSteps;

  struct fieldMetadata fieldInfo;

  void * cell_data;

  char fieldName[132];
  char input_basename[132];
  char * output_file, * output_template;
  char * input_file, * input_template;

  /* User the selected field name as base name for the vtk output */

  output_template = calloc((strlen(userInput.fieldName) + 7), sizeof(char));
  output_file = calloc((strlen(userInput.fieldName) + 15), sizeof(char));

  strcpy(output_template, userInput.fieldName);
  strcat(output_template, "_%d.vtk");

  /* Pre-construct input file names */

  strcpy(input_basename, userInput.dataFileName);

  input_template = calloc((strlen(input_basename) + 8), sizeof(char));
  input_file = calloc((strlen(input_basename) + 8), sizeof(char));

  strcpy(input_template, input_basename);
  strcat(input_template, "_%04d.nc");

  processedSteps = 0;

  /* ---------------
        User Input   
     --------------- */

  strcpy(fieldName,userInput.fieldName); // Variable Name in NetCDF file
  int level     = userInput.level;       // Level of selected variable

  int fileStart = userInput.startIdx;
  int fileEnd   = userInput.endIdx;

  /* --------------- */

  /* Loop over ICON input files */
 
  for ( fileNumber = fileStart; fileNumber < fileEnd+1; fileNumber++ ) {

    sprintf(input_file, input_template, fileNumber);

    printf("Open input file %s \n", input_file);

    iconFile = open_icon_output ( input_file );

    /* ... see what is in the NetCDF file */

    read_icon_dimensions ( iconFile, fieldName, &fieldInfo );

    if ( fieldInfo.nbrHorPoints != (int) get_num_grid_cells(grid) ) {
      printf ("Dimensions do not match!\n");
      printf ("We got %i horizontal points to process \n",fieldInfo.nbrHorPoints);
      printf ("but the provided grid consists of %i cell.\n", (int) get_num_grid_cells(grid));
      exit(EXIT_FAILURE);
    }

    /* ... memory of physical fields */

    get_memory ( &cell_data, fieldInfo );

    for ( timeStep = 0; timeStep < fieldInfo.nbrTimeSteps; timeStep++ ) {

      /* ... read data from NetCDF file */

      read_icon_timestep_level ( iconFile, cell_data, fieldInfo, timeStep, level );

      /* ... and convert fields to vtk format */

      sprintf(output_file, output_template, timeStep+processedSteps);

#ifdef DEBUG
      printf ("Write file %s \n", output_file );
#endif
      open_vtk_output_file( output_file, &vtkFile );
      init_vtk_output_file( grid, vtkFile );

      switch( fieldInfo.varType ) {
      case FLOAT:
        vtk_write_scalars_float ( vtkFile, (float*) cell_data, fieldInfo.nbrHorPoints, fieldName);
	break;
      case DOUBLE:
        vtk_write_scalars_double( vtkFile, (double*) cell_data, fieldInfo.nbrHorPoints, fieldName);
	break;
      default:
	fprintf(stdout, "Datatype not supported \n");
	exit(EXIT_FAILURE);
      }
#ifdef DEBUG
      printf ("Going to close %s \n", output_file );
#endif
      close_vtk_output_file(vtkFile);
    }
    close_icon_output ( iconFile );

    processedSteps = processedSteps +  fieldInfo.nbrTimeSteps;

    free_memory ( cell_data );
  }
  free(output_file);
  free(output_template);
}

/* Helper routines
   --------------- */

// taken from http://www.geoclub.de/viewtopic.php?f=54&t=29689
static void LLtoXYZ(double lon, double lat, double p_out[]) {

      static double const pi = 3.14159265358979323846;

      lat += pi * 0.5;
      p_out[0] = sin(lat) * cos(lon);
      p_out[1] = sin(lat) * sin(lon);
      p_out[2] = cos(lat);
}

static void get_grid_xyz_coordinates(struct grid grid, double * vertices) {

   unsigned i, num_corners;
   double lon, lat;

   double const rad = M_PI / 180.0;

   num_corners = get_num_grid_corners(grid);

   for (i = 0; i < num_corners; ++i) {
      lon = grid.cell_corners_x[get_corner_x_coord(grid, i)] * rad;
      lat = grid.cell_corners_y[get_corner_y_coord(grid, i)] * rad;
      LLtoXYZ(lon, lat, vertices + 3 * i);
   }
}

static void get_grid_cell_data(struct grid grid, unsigned * cell_data) {

   unsigned i, j, k;
   unsigned num_grid_cells;

   num_grid_cells = get_num_grid_cells(grid);

   for (i = 0, k = 0; i < num_grid_cells; ++i) {

      unsigned const * curr_cell_corners;
      unsigned num_cell_corners;

      curr_cell_corners = get_cell_corner_indices(grid, i);
      num_cell_corners = get_num_cell_corners(grid, i);

      for (j = 0; j < num_cell_corners; ++j)
         cell_data[k++] = curr_cell_corners[j];
   }
}
