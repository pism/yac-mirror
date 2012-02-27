#ifndef ICON_DATA_H
#define ICON_DATA_H

#include <stdlib.h>

#define FLOAT 0
#define DOUBLE 1

struct fieldMetadata {
  int varType;
  int varId;
  int nbrTimeSteps;
  int nbrLevels;
  int nbrHorPoints;
  int nbrBundles;
  int accumulatedSteps;
  int timeDim;
  int levelDim;
  int horizontalDim;
};

int status;

size_t *start, *count;

int open_icon_output ( char * input_file );

int close_icon_output ( int ncid );

void read_icon_dimensions ( int fileId, char * fieldName, 
                            struct fieldMetadata * fieldInfo );

void get_memory ( void ** data, struct fieldMetadata fieldInfo );

void free_memory ( void * data );

int read_icon_timestep_level ( int fileId, void * cell_data, struct fieldMetadata fieldInfo, int timestep, int level );

#endif // ICON_DATA_H
