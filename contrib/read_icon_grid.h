#include "grid.h"

/** \example test_read_icon.c
 * This contains examples for read_icon_grid.
 */

/**
 * reads in an icon grid netcdf file and generates a struct %grid from it
 * @param[out] icon_grid %grid structure that contains the icon grid
 * @param[in] filename name of the icon grid netcdf file
 */
void read_icon_grid(struct grid * icon_grid, char * filename);
