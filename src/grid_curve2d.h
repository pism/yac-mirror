#ifndef GRID_CURVE2D_H
#define GRID_CURVE2D_H

/** \file grid_curve2d.h
  * \brief Initialisation for curvilinear 2-dimensional grids
  *
 **/

void init_curve2d_grid(struct grid * grid, double * coordinates_x, 
                       double * coordinates_y, unsigned const num_cells[2],
                       unsigned const cyclic[2]);

void init_packed_curve2d_grid(struct grid * grid, double * dble_buf, unsigned * dble_buf_data_size,
                              unsigned * uint_buf, unsigned * uint_buf_data_size);

#endif // GRID_CURVE2D_H
