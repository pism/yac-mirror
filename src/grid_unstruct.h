#ifndef GRID_UNSTRUCT_H
#define GRID_UNSTRUCT_H

#include "grid.h"

void init_unstruct_grid(struct grid * grid, double * coordinates_x, 
                        double * coordinates_y, unsigned num_vertices,
                        struct dep_list cell_to_vertex);

#endif // GRID_UNSTRUCT_H
