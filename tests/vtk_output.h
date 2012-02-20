#ifndef VTK_OUTPUT_H
#define VTK_OUTPUT_H

void vtk_write_header(FILE * file, char * name);
void vtk_write_point_data(FILE * file, double * point_data, unsigned num_points);
void vtk_write_cell_data(FILE * file, unsigned * cell_corners,
                         unsigned * num_points_per_cell, unsigned num_cells);
void vtk_write_scalars_uint(FILE * file, unsigned * scalars, unsigned num_cells,
                            char * name);
void vtk_write_scalars_int(FILE * file, int * scalars, unsigned num_cells,
                           char * name);

#endif // VTK_OUTPUT_H
