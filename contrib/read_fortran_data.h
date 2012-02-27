#ifndef FORTRAN_DATA_H
#define FORTRAN_DATA_H

#include <stdlib.h>

void read_fortran_dimensions ( FILE *fileId, struct fieldMetadata * fieldInfo, int numCells );

void read_fortran_data ( double * cell_data, struct fieldMetadata fieldInfo, FILE *fileId);

#endif
