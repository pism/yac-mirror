#include <stdlib.h>
#include <stdio.h>

#include "vtk_output.h"

#define WRITE_ASCII

struct VTK_FILE_ {

   FILE * file;
};

VTK_FILE * vtk_open(const char * filename, const char * title) {

   VTK_FILE * vtk_file = malloc(1 * sizeof(*vtk_file));
   FILE * file;

   file = fopen(filename, "w+");
   vtk_file->file = file;

   fprintf(file, "# vtk DataFile Version 2.0\n");
   fprintf(file, "%s\n", title);
#ifdef WRITE_ASCII
   fprintf(file, "ASCII\n");
#else
   fprintf(file, "BINARY\n");
#endif
   fprintf(file, "DATASET UNSTRUCTURED_GRID\n");

   return vtk_file;
}

void vtk_write_point_data(VTK_FILE * vtk_file, double * point_data, unsigned num_points) {

   FILE * file = vtk_file->file;

   unsigned i;

   fprintf(file, "POINTS %d double\n", num_points);
#ifdef WRITE_ASCII
   for (i = 0; i < num_points; ++i)
      fprintf(file, "%f %f %f\n", point_data[i*3+0], point_data[i*3+1], point_data[i*3+2]);
#else
   fwrite(point_data, sizeof(*point_data), 3 * num_points, file);
   fprintf(file, "\n");
#endif
}

void vtk_write_cell_data(VTK_FILE * vtk_file, unsigned * cell_corners,
                         unsigned * num_points_per_cell, unsigned num_cells) {

   FILE * file = vtk_file->file;

   unsigned i, j, k;
   unsigned total_num_cell_corners = 0;

   for (i = 0; i < num_cells; ++i)
      total_num_cell_corners += num_points_per_cell[i];

   fprintf(file, "CELLS %d %d\n", num_cells, total_num_cell_corners + num_cells);

   for (i = 0, k = 0; i < num_cells; ++i) {

#ifdef WRITE_ASCII
      fprintf(file, "%d", num_points_per_cell[i]);
      for (j = 0; j < num_points_per_cell[i]; ++j)
         fprintf(file, " %d", cell_corners[k++]);
      fprintf(file, "\n");
#else
      fwrite(num_points_per_cell+i, sizeof(*num_points_per_cell), 1, file);
      fwrite(cell_corners+k, sizeof(*cell_corners), num_points_per_cell[i], file);
      k += num_points_per_cell[i];
#endif
   }
#ifndef WRITE_ASCII
   fprintf(file, "\n");
#endif

   fprintf(file, "CELL_TYPES %d\n", num_cells);
   for (i = 0; i < num_cells; ++i) {

#ifdef WRITE_ASCII
      fprintf(file, "7\n");
#else
      unsigned dummy = 7;
      fwrite(&dummy, sizeof(dummy), 1, file);
#endif
   }
#ifndef WRITE_ASCII
   fprintf(file, "\n");
#endif

   fprintf(file, "CELL_DATA %d\n", num_cells);

   fprintf(file, "SCALARS cell_ids int 1\n");
   fprintf(file, "LOOKUP_TABLE default\n");
   for (i = 0; i < num_cells; ++i) {
#ifdef WRITE_ASCII
      fprintf(file, "%d\n", i);
#else
      fwrite(&i, sizeof(i), 1, file);
#endif
   }
#ifndef WRITE_ASCII
   fprintf(file, "\n");
#endif
}

void vtk_write_cell_scalars_uint(VTK_FILE * vtk_file, unsigned * scalars,
                                 unsigned num_cells, char * name) {

   FILE * file = vtk_file->file;

   unsigned i;

   fprintf(file, "SCALARS %s unsigned_int 1\n", name);
   fprintf(file, "LOOKUP_TABLE default\n");
#ifdef WRITE_ASCII
   for (i = 0; i < num_cells; ++i) {
      fprintf(file, "%d\n", scalars[i]);
   }
#else
   fwrite(scalars, sizeof(*scalars), num_cells, file);
   fprintf(file, "\n");
#endif
}

void vtk_write_cell_scalars_int(VTK_FILE * vtk_file, int * scalars,
                                unsigned num_cells, char * name) {

   FILE * file = vtk_file->file;

   unsigned i;

   fprintf(file, "SCALARS %s int 1\n", name);
   fprintf(file, "LOOKUP_TABLE default\n");
#ifdef WRITE_ASCII
   for (i = 0; i < num_cells; ++i) {
      fprintf(file, "%d\n", scalars[i]);
   }
#else
   fwrite(scalars, sizeof(*scalars), num_cells, file);
   fprintf(file, "\n");
#endif
}

void vtk_write_cell_scalars_float(VTK_FILE * vtk_file, float * scalars,
                                  unsigned num_cells, char * name) {

   FILE * file = vtk_file->file;

   unsigned i;

   fprintf(file, "SCALARS %s float 1\n", name);
   fprintf(file, "LOOKUP_TABLE default\n");
#ifdef WRITE_ASCII
   for (i = 0; i < num_cells; ++i) {
      fprintf(file, "%f\n", scalars[i]);
   }
#else
   fwrite(scalars, sizeof(*scalars), num_cells, file);
   fprintf(file, "\n");
#endif
}

void vtk_write_cell_scalars_double(VTK_FILE * vtk_file, double * scalars,
                                   unsigned num_cells, char * name) {

   FILE * file = vtk_file->file;

   unsigned i;

   fprintf(file, "SCALARS %s double 1\n", name);
   fprintf(file, "LOOKUP_TABLE default\n");
#ifdef WRITE_ASCII
   for (i = 0; i < num_cells; ++i) {
      fprintf(file, "%f\n", scalars[i]);
   }
#else
   fwrite(scalars, sizeof(*scalars), num_cells, file);
   fprintf(file, "\n");
#endif
}

void vtk_close(VTK_FILE * vtk_file) {

   FILE * file = vtk_file->file;

   fclose(file);

   free(vtk_file);
}
