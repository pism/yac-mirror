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
//#define VERBOSE
#include <stdio.h>
#include <netcdf.h>

#include "read_woa_data.h"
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

int open_woa_output ( char * input_file ) {

  int ncid;

  int status = nc_open(input_file, NC_NOWRITE, &ncid);
  if (status != NC_NOERR) handle_error(status);

  return ncid;
}

/* ------------------------------------------------ */

void close_woa_output ( int ncid ) {
    int status = nc_close(ncid);
    if (status != NC_NOERR) handle_error(status);
}

/* ------------------------------------------------ */

void read_woa_dimensions ( int fileId, char * fieldName,
                            struct fieldMetadata * fieldInfo ) {

  int varNdims;
  int varDimids[NC_MAX_VAR_DIMS];   // dimension NetCDF IDs

  int varId;
  nc_type varType;
  int timeId;
  int depthId;
  int latId, lonId;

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
  if (status != NC_NOERR) handle_error(status);

  status = nc_inq_dimid ( fileId, "lon", &lonId );
  if (status != NC_NOERR) handle_error(status);

  status = nc_inq_dimid ( fileId, "lat", &latId );
  if (status != NC_NOERR) handle_error(status);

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
  fieldInfo->nbrLatPoints = 1;
  fieldInfo->nbrLonPoints = 1;
  fieldInfo->timeDim      = -1;
  fieldInfo->latDim       = -1;
  fieldInfo->lonDim       = -1;
  fieldInfo->levelDim     = -1;

  for ( i = 0; i < varNdims; i++ ) {

    fieldInfo->start[i] = 0;

    status = nc_inq_dimlen( fileId, varDimids[i], &fieldInfo->count[i]);
    if (status != NC_NOERR) handle_error(status);

  }

  for ( i = 0; i < varNdims; i++ ) {
    if ( varDimids[i] == timeId  ) {
      fieldInfo->nbrTimeSteps = fieldInfo->count[i];
      fieldInfo->timeDim = i;
#ifdef VERBOSE
      printf ("number of time steps in file  %i \n",  fieldInfo->nbrTimeSteps);
#endif
    }
    if ( varDimids[i] == depthId ) {
      fieldInfo->nbrLevels    = fieldInfo->count[i];
      fieldInfo->levelDim = i;
#ifdef VERBOSE
      printf ("number of levels for field    %i \n",  fieldInfo->nbrLevels);
#endif
    }
    if ( varDimids[i] == latId  ) {
      fieldInfo->nbrLatPoints = fieldInfo->count[i];
      fieldInfo->latDim = i;
#ifdef VERBOSE
      printf ("number of horizontal lon data  %i \n",  fieldInfo->nbrLatPoints);
#endif
    }
    if ( varDimids[i] == lonId  ) {
      fieldInfo->nbrLonPoints = fieldInfo->count[i];
      fieldInfo->lonDim = i;
#ifdef VERBOSE
      printf ("number of horizontal data lat  %i \n",  fieldInfo->nbrLonPoints);
#endif
    }
  }
}

/* ------------------------------------------------ */

void get_woa_memory ( void ** cell_data, struct fieldMetadata fieldInfo ) {

  switch(fieldInfo.varType) {
  case FLOAT:
    *cell_data = xmalloc ( fieldInfo.nbrLatPoints * fieldInfo.nbrLonPoints * sizeof( float ) );
#ifdef VERBOSE
    printf ("Allocated %i elements with datatype NC_FLOAT.\n", fieldInfo.nbrLatPoints * fieldInfo.nbrLonPoints);
#endif
    break;
  case DOUBLE:
    *cell_data = xmalloc ( fieldInfo.nbrLatPoints * fieldInfo.nbrLonPoints * sizeof ( double ) );
#ifdef VERBOSE
    printf ("Allocated %i elements with datatype NC_DOUBLE.\n", fieldInfo.nbrLatPoints * fieldInfo.nbrLonPoints);
#endif
    break;
  default:
    fprintf(stdout, "get_memory: datatype not supported %i %i %i \n", fieldInfo.varType, FLOAT, DOUBLE);
    exit(EXIT_FAILURE);
  }
}

/* ------------------------------------------------ */

void free_woa_memory ( void * data ) {
  free(data);
}

/* ------------------------------------------------ */

void read_woa_timestep_level ( int fileId, void * cell_data, struct fieldMetadata fieldInfo, int timeStep, int level ) {

  /* ... extract one level */

  if ( fieldInfo.levelDim > -1 ) {
    fieldInfo.start[fieldInfo.levelDim] = level-1;
    fieldInfo.count[fieldInfo.levelDim] = 1;
#ifdef VERBOSE
    printf ("depth start and count %i %i \n", (int) fieldInfo.start[fieldInfo.levelDim], (int) fieldInfo.count[fieldInfo.levelDim]);
#endif
    if ( level > fieldInfo.nbrLevels ) {
      printf ("A maximum of %i levels/layers is available for the selected field! \n",fieldInfo.nbrLevels);
      exit(EXIT_FAILURE);
    }
  }

  /* ... extract one timestep */

  if ( fieldInfo.timeDim > -1 ) {
    fieldInfo.start[fieldInfo.timeDim] = timeStep-1;
    fieldInfo.count[fieldInfo.timeDim] = 1;
#ifdef VERBOSE
    printf ("time start and count %i %i \n", (int) fieldInfo.start[fieldInfo.timeDim], (int) fieldInfo.count[fieldInfo.timeDim]);
#endif
  }

  /* ... extract one horizontal data set */

  if ( fieldInfo.latDim > -1 ) {
    fieldInfo.start[fieldInfo.latDim] = 0 ;
    fieldInfo.count[fieldInfo.latDim] = fieldInfo.nbrLatPoints ;
#ifdef VERBOSE
    printf ("lat  start and count %i %i \n", (int) fieldInfo.start[fieldInfo.latDim], (int) fieldInfo.count[fieldInfo.latDim]);
#endif
  }
  if ( fieldInfo.lonDim > -1 ) {
    fieldInfo.start[fieldInfo.lonDim] = 0 ;
    fieldInfo.count[fieldInfo.lonDim] = fieldInfo.nbrLonPoints ;
  #ifdef VERBOSE
    printf ("lon  start and count %i %i \n", (int) fieldInfo.start[fieldInfo.lonDim], (int) fieldInfo.count[fieldInfo.lonDim]);
  #endif
  }
#ifdef VERBOSE
  printf (" -------------------- \n ");
#endif
  /* ... get data from netcdf file */

  int status = nc_get_vara ( fileId, fieldInfo.varId, fieldInfo.start, fieldInfo.count, cell_data);
  if (status != NC_NOERR) handle_error(status);

}

