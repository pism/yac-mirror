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
  char **fieldName;
  int  numFields;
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
  char fieldstring[128];
  char *fieldname;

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

    printf ("Enter field names separated by ',' : ");
    if ( scanf ("%s",  fieldstring) != 1 ) printf("failed to read field name.\n");

    printf ("Enter level: ");
    if ( scanf ("%d", &userInput.level) != 1 ) printf("failed to read level. \n");

    fieldname = strtok (fieldstring,",");
  
    userInput.fieldName = (char**) malloc( 32 * sizeof(char*));

    userInput.numFields = 0;

    while (fieldname != NULL) {
      userInput.fieldName[userInput.numFields] = (char*) malloc( 32 * sizeof(char));
      strcpy(userInput.fieldName[userInput.numFields],fieldname);
      fieldname = strtok (NULL, " ,");
      userInput.numFields++; 
    }
    write_vtk_field (icon_grid, userInput);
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

  int fieldNumber;
  int fileNumber;
  int timeStep;
  int processedSteps;

  struct fieldMetadata * fieldInfo;
  struct fieldMetadata fieldMeta;

  char input_basename[132];
  char * outputFile_template, * outputFile;
  char * inputFile, * inputFile_template;

  void * field_data;

  /* Create a vtk output file out of the field names to be converted */

  /* TODO:

     calculate the total length of the string including underscore */

  outputFile_template = calloc( 132 , sizeof(char));

  for ( fieldNumber = 0; fieldNumber < userInput.numFields; fieldNumber++ ) {
    strcat(outputFile_template,userInput.fieldName[fieldNumber]);
    strcat(outputFile_template,"_");
  }

  /* .vtk plus integer number with 6 digits (gives space for 10^6 timesteps) */

  outputFile = calloc((strlen(outputFile_template) + 10), sizeof(char));

  strcat(outputFile_template, "%d.vtk");

  /* Pre-construct input file names */

  strcpy(input_basename, userInput.dataFileName);

  /* TODO:

     calculate the total length of the string including underscore based
     on start and end Idx or later based on the date string or import a file list */

  inputFile_template = calloc((strlen(input_basename) + 8), sizeof(char));
  inputFile          = calloc((strlen(input_basename) + 8), sizeof(char));

  strcpy(inputFile_template, input_basename);
  strcat(inputFile_template, "_%04d.nc");

  processedSteps = 0;

  /* Loop over ICON input files */
 
  for ( fileNumber = userInput.startIdx ; fileNumber < userInput.endIdx+1; fileNumber++ ) {

    sprintf(inputFile, inputFile_template, fileNumber);

    printf("Open input file %s \n", inputFile);

    iconFile = open_icon_output ( inputFile );

    /* ... see what is in the NetCDF file */

    fieldInfo = malloc ( userInput.numFields * sizeof(*fieldInfo) );

    for ( fieldNumber = 0; fieldNumber < userInput.numFields; fieldNumber++ ) {

      read_icon_dimensions ( iconFile, userInput.fieldName[fieldNumber], &fieldInfo[fieldNumber] );

      if ( fieldInfo[fieldNumber].nbrHorPoints != (int) get_num_grid_cells(grid) ) {
	printf ("Dimensions do not match!\n");
	printf ("We got %i horizontal points to process \n",fieldInfo[fieldNumber].nbrHorPoints);
	printf ("but the provided grid consists of %i cell.\n", (int) get_num_grid_cells(grid));
	exit(EXIT_FAILURE);
      }
    }

    /* ... memory of physical fields, assumes that dimensions are identical for all fields. */

    fieldMeta = fieldInfo[0];

    get_memory ( &field_data, fieldMeta );

    for ( timeStep = 0; timeStep < fieldInfo[0].nbrTimeSteps; timeStep++ ) {

      sprintf(outputFile, outputFile_template, timeStep+processedSteps);

#ifdef DEBUG
      printf ("Write file %s \n", outputFile );
#endif
      open_vtk_output_file( outputFile, &vtkFile );
      init_vtk_output_file( grid, vtkFile );

      for ( fieldNumber = 0; fieldNumber < userInput.numFields; fieldNumber++ ) {

        /* ... read data from NetCDF file */

        read_icon_timestep_level ( iconFile, field_data, fieldInfo[fieldNumber],
                                   timeStep, userInput.level );

        /* ... and convert fields to vtk format */

	switch( fieldInfo[fieldNumber].varType ) {
	case FLOAT:
	  vtk_write_scalars_float ( vtkFile, (float*) field_data, fieldInfo[fieldNumber].nbrHorPoints,
                                    userInput.fieldName[fieldNumber]);
	  break;
	case DOUBLE:
	  vtk_write_scalars_double( vtkFile, (double*) field_data, fieldInfo[fieldNumber].nbrHorPoints,
                                    userInput.fieldName[fieldNumber]);
	  break;
	default:
	  fprintf(stdout, "Datatype not supported \n");
	  exit(EXIT_FAILURE);
	}
      }
#ifdef DEBUG
      printf ("Going to close %s \n", outputFile );
#endif
      close_vtk_output_file(vtkFile);
    }
    close_icon_output ( iconFile );

    processedSteps = processedSteps +  fieldInfo[0].nbrTimeSteps;

    free_memory ( field_data );
  }
  free(outputFile);
  free(outputFile_template);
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
