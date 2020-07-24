/*
 * Keywords:
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler <rene.redler@mpimet.mpg.de>
 * URL: https://doc.redmine.dkrz.de/YAC/html/index.html
 *
 * This file is part of YAC.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are  permitted provided that the following conditions are
 * met:
 *
 * Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
 *
 * Redistributions in binary form must reproduce the above copyright
 * notice, this list of conditions and the following disclaimer in the
 * documentation and/or other materials provided with the distribution.
 *
 * Neither the name of the DKRZ GmbH nor the names of its contributors
 * may be used to endorse or promote products derived from this software
 * without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS
 * IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
 * TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
 * PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER
 * OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */
#include <stdio.h>

#include <netcdf.h>

#include "read_icon_data.h"
#include "utils.h"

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

  int status = nc_open(input_file, NC_NOWRITE, &ncid);
  if (status != NC_NOERR) handle_error(status);

  return ncid;
}

/* ------------------------------------------------ */

void close_icon_output ( int ncid ) {
    int status = nc_close(ncid);
    if (status != NC_NOERR) handle_error(status);
}

/* ------------------------------------------------ */

void read_icon_dimensions ( int fileId, char * fieldName,
                            struct fieldMetadata * fieldInfo ) {

  int varNdims;
  int varDimids[NC_MAX_VAR_DIMS];   // dimension NetCDF IDs

  int varId;
  nc_type varType;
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

  status = nc_inq_dimid ( fileId, "ncells", &cellId );
  if (status != NC_NOERR) {
     status = nc_inq_dimid ( fileId, "cell", &depthId );
     if (status != NC_NOERR) handle_error(status);
  }

  fieldInfo->start = ( size_t * ) xmalloc ( varNdims * sizeof (size_t) );
  fieldInfo->count = ( size_t * ) xmalloc ( varNdims * sizeof (size_t) );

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

    fieldInfo->start[i] = 0;

    status = nc_inq_dimlen( fileId, varDimids[i], &fieldInfo->count[i]);
    if (status != NC_NOERR) handle_error(status);

  }

  for ( i = 0; i < varNdims; i++ ) {
    if ( varDimids[i] == timeId  ) {
      fieldInfo->nbrTimeSteps = fieldInfo->count[i];
      fieldInfo->timeDim = i;
#ifdef DEBUG
      printf ("number of time steps in file %i \n",  fieldInfo->nbrTimeSteps);
#endif
    }
    if ( varDimids[i] == depthId ) {
      fieldInfo->nbrLevels    = fieldInfo->count[i];
      fieldInfo->levelDim = i;
#ifdef DEBUG
      printf ("number of levels for field   %i \n",  fieldInfo->nbrLevels);
#endif
    }
    if ( varDimids[i] == cellId  ) {
      fieldInfo->nbrHorPoints = fieldInfo->count[i];
      fieldInfo->horizontalDim = i;
#ifdef DEBUG
      printf ("number of horizontal data    %i \n",  fieldInfo->nbrHorPoints);
#endif
    }
  }
}

/* ------------------------------------------------ */

void get_memory ( void ** cell_data, struct fieldMetadata fieldInfo ) {

  switch(fieldInfo.varType) {
  case FLOAT:
    *cell_data = xmalloc ( fieldInfo.nbrHorPoints * sizeof( float ) );
#ifdef DEBUG
    printf ("Allocated %i elements with datatype NC_FLOAT.\n", fieldInfo.nbrHorPoints);
#endif
    break;
  case DOUBLE:
    *cell_data = xmalloc ( fieldInfo.nbrHorPoints * sizeof ( double ) );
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

void read_icon_timestep_level ( int fileId, void * cell_data, struct fieldMetadata fieldInfo, int timeStep, int level ) {

  /* ... extract one level */

  if ( fieldInfo.levelDim > -1 ) {
    fieldInfo.start[fieldInfo.levelDim] = level-1;
    fieldInfo.count[fieldInfo.levelDim] = 1;
#ifdef DEBUG
    printf ("depth start and count %i %i \n", (int) fieldInfo.start[fieldInfo.levelDim], (int) fieldInfo.count[fieldInfo.levelDim]);
#endif
    if ( level > fieldInfo.nbrLevels ) {
      printf ("A maximum of %i levels/layers is available for the selected field! \n",fieldInfo.nbrLevels);
      exit(EXIT_FAILURE);
    }
  }

  /* ... extract one timestep */

  if ( fieldInfo.timeDim > -1 ) {
    fieldInfo.start[fieldInfo.timeDim] = timeStep;
    fieldInfo.count[fieldInfo.timeDim] = 1;
#ifdef DEBUG
    printf ("time  start and count %i %i \n", (int) fieldInfo.start[fieldInfo.timeDim], (int) fieldInfo.count[fieldInfo.timeDim]);
#endif
  }

  /* ... extract one horizontal data set */

  if ( fieldInfo.horizontalDim > -1 ) {
    fieldInfo.start[fieldInfo.horizontalDim] = 0 ;
    fieldInfo.count[fieldInfo.horizontalDim] = fieldInfo.nbrHorPoints ;
#ifdef DEBUG
    printf ("cell  start and count %i %i \n", (int) fieldInfo.start[fieldInfo.horizontalDim], (int) fieldInfo.count[fieldInfo.horizontalDim]);
#endif
  }
#ifdef DEBUG
  printf (" -------------------- \n ");
#endif
  /* ... get data from netcdf file */

  int status = nc_get_vara ( fileId, fieldInfo.varId, fieldInfo.start, fieldInfo.count, cell_data);
  if (status != NC_NOERR) handle_error(status);

}

