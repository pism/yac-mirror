#define DEBUG
#include <stdio.h>
#include <netcdf.h>

#include "read_icon_data.h"

/* ------------------------------------------------ */

static void handle_error(int status) {
  const char *err_string;
  err_string = nc_strerror(status);
  printf ("%s \n", err_string);
  if (status != NC_NOERR) {
    exit(EXIT_FAILURE);
  }
}

/* ------------------------------------------------ */

int open_icon_output ( char * input_file ) {

  int ncid;

  status = nc_open(input_file, NC_NOWRITE, &ncid);
  if (status != NC_NOERR) handle_error(status);

  return ncid;
}

/* ------------------------------------------------ */

int close_icon_output ( int ncid ) {
    status = nc_close(ncid);
    if (status != NC_NOERR) handle_error(status);
}

/* ------------------------------------------------ */

void read_icon_dimensions ( int fileId, char * fieldName,
                            struct fieldMetadata * fieldInfo ) {

  int varNdims;
  int varDimids[NC_MAX_VAR_DIMS];   // dimension NetCDF IDs

  int varId;
  int varType;
  int timeId;
  int depthId;
  int cellId;

  int status;

  int i;

  status = nc_inq_varid ( fileId, fieldName, &varId);
  if (status != NC_NOERR) handle_error(status);

  status = nc_inq_vartype ( fileId, varId, &varType );
  if (status != NC_NOERR) handle_error(status);

  status = nc_inq_varndims ( fileId, varId, &varNdims);
  if (status != NC_NOERR) handle_error(status);

  status = nc_inq_vardimid ( fileId, varId, varDimids);
  if (status != NC_NOERR) handle_error(status);

  status = nc_inq_dimid ( fileId, "time", &timeId );
  if (status != NC_NOERR) handle_error(status);

  status = nc_inq_dimid ( fileId, "depth", &depthId );
  if (status != NC_NOERR) {
     status = nc_inq_dimid ( fileId, "lev", &depthId );
     if (status != NC_NOERR) handle_error(status);
  }

  status = nc_inq_dimid ( fileId, "cell", &cellId );
  if (status != NC_NOERR) handle_error(status);

  start = ( size_t * ) malloc ( varNdims * sizeof (size_t) );
  count = ( size_t * ) malloc ( varNdims * sizeof (size_t) );

  switch(varType) {
  case NC_FLOAT:
    fieldInfo->varType = FLOAT;
    break;
  case NC_DOUBLE:
    fieldInfo->varType = DOUBLE;
    break;
  default:
    fprintf(stdout, "Datatype not supported %i %i %i \n", varType, NC_FLOAT, NC_DOUBLE);
    exit(EXIT_FAILURE);
  }

  fieldInfo->varId   = varId;

  /* set defaults */

  fieldInfo->nbrLevels    = 1;
  fieldInfo->nbrTimeSteps = 1;
  fieldInfo->nbrHorPoints = 1;
  fieldInfo->timeDim       = -1;
  fieldInfo->levelDim      = -1;
  fieldInfo->horizontalDim = -1;

  for ( i = 0; i < varNdims; i++ ) {

    start[i] = 0;

    status = nc_inq_dimlen( fileId, varDimids[i], &count[i]);
    if (status != NC_NOERR) handle_error(status);

  }

  for ( i = 0; i < varNdims; i++ ) {
    if ( varDimids[i] == timeId  ) {
      fieldInfo->nbrTimeSteps = count[i];
      fieldInfo->timeDim = i;
    }
    if ( varDimids[i] == depthId ) {
      fieldInfo->nbrLevels    = count[i];
      fieldInfo->levelDim = i;
    }
    if ( varDimids[i] == cellId  ) {
      fieldInfo->nbrHorPoints = count[i];
      fieldInfo->horizontalDim = i;
    }
  }

#ifdef DEBUG
  printf ("number of time steps in file %i \n",  fieldInfo->nbrTimeSteps);
  printf ("number of levels for field   %i \n",  fieldInfo->nbrLevels);
  printf ("number of horizontal data    %i \n",  fieldInfo->nbrHorPoints);
#endif

}

/* ------------------------------------------------ */

void get_memory ( void ** cell_data, struct fieldMetadata fieldInfo ) {

  switch(fieldInfo.varType) {
  case FLOAT:
    *cell_data = malloc ( fieldInfo.nbrHorPoints * sizeof( float ) );
#ifdef DEBUG
    printf ("Allocated %i elements with datatype NC_FLOAT.\n", fieldInfo.nbrHorPoints);
#endif
    break;
  case DOUBLE:
    *cell_data = malloc ( fieldInfo.nbrHorPoints * sizeof ( double ) );
#ifdef DEBUG
    printf ("Allocated %i elements with datatype NC_DOUBLE.\n", fieldInfo.nbrHorPoints);
#endif
    break;
  default:
    fprintf(stdout, "get_memory: datatype not supported %i %i %i \n", fieldInfo.varType, FLOAT, DOUBLE);
    exit(EXIT_FAILURE);
  }
}

/* ------------------------------------------------ */

void free_memory ( void * data ) {
  free(data);
}

/* ------------------------------------------------ */

int read_icon_timestep_level ( int fileId, void * cell_data, struct fieldMetadata fieldInfo, int timeStep, int level ) {

  /* ... extract one level */

  if ( fieldInfo.levelDim > -1 ) {
    start[fieldInfo.levelDim] = level-1;
    count[fieldInfo.levelDim] = 1;
    if ( level > fieldInfo.nbrLevels ) {
      printf ("A maximum of %i levels/layers is available for the selected field! \n",fieldInfo.nbrLevels);
      exit(EXIT_FAILURE);
    }
  }

  /* ... extract one timestep */

  if ( fieldInfo.timeDim > -1 ) {
    start[fieldInfo.timeDim] = timeStep;
    count[fieldInfo.timeDim] = 1;
  }

  /* ... extract one horizontal data set */

  if ( fieldInfo.horizontalDim > -1 ) {
    start[fieldInfo.horizontalDim] = 0 ;
    count[fieldInfo.horizontalDim] = fieldInfo.nbrHorPoints ;
  }

#ifdef DEBUG
  printf ("depth start and count %i %i \n", (int) start[fieldInfo.levelDim],      (int) count[fieldInfo.levelDim]);
  printf ("cell  start and count %i %i \n", (int) start[fieldInfo.horizontalDim], (int) count[fieldInfo.horizontalDim]);
  printf ("time  start and count %i %i \n", (int) start[fieldInfo.timeDim],       (int) count[fieldInfo.timeDim]);
  printf (" -------------------- \n ");
#endif

  /* ... get data from netcdf file */

  status = nc_get_vara ( fileId, fieldInfo.varId, start, count, cell_data);
  if (status != NC_NOERR) handle_error(status);

}
