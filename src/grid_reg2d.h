#ifndef GRID_REG2D_H
#define GRID_REG2D_H

#include "grid.h"

void init_reg2d_grid(struct grid * grid, double * coordinates_x, 
                     double * coordinates_y, unsigned const num_cells[2],
                     unsigned const cyclic[2]);

void init_packed_reg2d_grid(struct grid * grid, double * dble_buf, unsigned * dble_buf_data_size,
                            unsigned * uint_buf, unsigned * uint_buf_data_size);

#endif // GRID_REG2D_H
