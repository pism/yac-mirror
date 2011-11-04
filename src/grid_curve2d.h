#ifndef GRID_CURVE2D_H
#define GRID_CURVE2D_H

void init_curve2d_grid(struct grid * grid, double * coordinates_x, 
                       double * coordinates_y, unsigned const num_cells[2],
                       unsigned const cyclic[2]);

#endif // GRID_CURVE2D_H
