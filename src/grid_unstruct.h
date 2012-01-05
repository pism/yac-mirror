#ifndef GRID_UNSTRUCT_H
#define GRID_UNSTRUCT_H

/** \file grid_unstruct.h
  * \brief Initialisation for 2-dimensional unstructured grids
  *
 **/

#include "grid.h"

void init_unstruct_grid(struct grid * grid, double * coordinates_x, 
                        double * coordinates_y, unsigned num_vertices,
                        struct dep_list cell_to_vertex);

void init_packed_unstruct_grid(struct grid * grid, double * dble_buf, unsigned * dble_buf_data_size,
                               unsigned * uint_buf, unsigned * uint_buf_data_size);

#endif // GRID_UNSTRUCT_H
