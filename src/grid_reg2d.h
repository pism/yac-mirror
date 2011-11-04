#ifndef GRID_REG2D_H
#define GRID_REG2D_H

#include "grid.h"

void init_reg2d_grid(struct grid * grid, double * coordinates_x, 
                     double * coordinates_y, unsigned const num_cells[2],
                     unsigned const cyclic[2]);

#endif // GRID_REG2D_H
