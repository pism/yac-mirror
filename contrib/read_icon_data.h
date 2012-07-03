#ifndef ICON_DATA_H
#define ICON_DATA_H

#include <stdlib.h>

#define FLOAT 0
#define DOUBLE 1

/** \file read_icon_data.h
  * \brief general routines for reading ICON output NetCDF files
  *
  * These routines should be called in a specific order:
  *
  * -# \ref open_icon_output
  * -# \ref read_fortran_data
  * -# \ref read_icon_dimensions
  * -# \ref get_memory
  * -# \ref read_icon_timestep_level
  * -# \ref free_memory
  * -# \ref close_icon_output
  *
  * \remark These routines are adapted to read the current ICON NetCDF output.
  * \remark It is assumed that the horizonal dimension is available in a 1d array cell,
  * \remark the vertical information can be accessed via depth, and time via time.
 **/



struct fieldMetadata {
  int varType;          //!< NetCDF data type
  int varId;            //!< NetCDF variable ID
  int nbrTimeSteps;     //!< number of timesteps contained in the NetCDF file
  int nbrLevels;        //!< number of vertical levels/layers contained in the NetCDF file
  int nbrHorPoints;     //!< number of horizonal cells contained in the NetCDF file
  int nbrBundles;       //!< number of bundles, specific for the ICON coupler restart file
  int accumulatedSteps; //!< number of accumulated time steps, specific for the ICON coupler restart file
  int timeDim;          //!< dimension index from NetCDF containing the time 
  int levelDim;         //!< dimension index from NetCDF containing the vertical 
  int horizontalDim;    //!< dimension index from NetCDF containing the horizontal
  size_t *start, *count;  //!< arrays holding start and end indices for the array subsections that are to be extracted from the full NetCDF array
};

int status;             //!< status which is returned by NetCDF function calls 


/**
 * To open a NetCDF file
 * @param[in] input_file file name of the NetCDF input file including the file extension
 * The function returns an integer value (the NetCDF ID) which has to be used by subsequent calls
 * when this file is accessed. 
 */
int open_icon_output ( char * input_file );

/**
 * To close a NetCDF file
 * @param[in] fileId NetCDF file ID as it was returned by open_icon_output
 */
void close_icon_output ( int fileId );

/**
 * To read in the dimensions for arrays stored in the file
 * @param[in]  fileId    NetCDF file ID as it was returned by open_icon_output
 * @param[in]  fieldName of the array that shall be read in
 * @param[out] fieldInfo metadata information for the array
 */
void read_icon_dimensions ( int fileId, char * fieldName, 
                            struct fieldMetadata * fieldInfo );

/**
 * To get the appropriate memory for the data to be read in (float or double)
 * @param[out] data      memory that is allocated based in information contained in fieldInfo 
 * @param[in]  fieldInfo metadata information for the array
 */
void get_memory ( void ** data, struct fieldMetadata fieldInfo );

/**
 * To release allocated memory
 * @param[in]  data memory for data from NetCDF file
 */
void free_memory ( void * data );

/**
 * To read in on timestep of one particular field
 * @param[in]  fileId    NetCDF file ID as it was returned by open_icon_output
 * @param[out] cell_data one level of the requested field
 * @param[out] fieldInfo metadata information for the array
 * @param[in]  timestep  to read from the NetCDF file
 * @param[in]  level     vertical level to read from the NetCDF file
 */
void read_icon_timestep_level ( int fileId, void * cell_data, struct fieldMetadata fieldInfo, int timestep, int level );

#endif // ICON_DATA_H
