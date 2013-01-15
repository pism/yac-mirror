#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "vtk_output.h"
#include "utils.h"

#define WRITE_ASCII

enum scalars_dt {
   INT = 0,
   UINT = 1,
   FLOAT = 2,
   DOUBLE = 3,
};

const char * scalars_dt_names[4] = {
   "int",
   "unsigned_int",
   "float",
   "double"
};

struct VTK_FILE_ {

   FILE * file;

   unsigned num_cells;

   struct {
      enum scalars_dt dt;
      void * data;
      char * name;
   } * scalars_cell_data;
   unsigned num_scalars_cell_data;
};

VTK_FILE * vtk_open(const char * filename, const char * title) {

   VTK_FILE * vtk_file = malloc(1 * sizeof(*vtk_file));
   FILE * file;

   file = fopen(filename, "w+");
   vtk_file->file = file;
   vtk_file->scalars_cell_data = NULL;
   vtk_file->num_scalars_cell_data = 0;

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

   vtk_file->num_cells = num_cells;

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

}

void vtk_write_cell_scalars(VTK_FILE * vtk_file, void * scalars,
                            unsigned num_cells, char * name, enum scalars_dt dt) {

   if (vtk_file->num_cells != num_cells)
      abort_message("ERROR: vtk_write_cell_scalars number of cells does not match\n",
                    __FILE__, __LINE__);

   int scalar_index = vtk_file->num_scalars_cell_data++;
                    
   vtk_file->scalars_cell_data = realloc(vtk_file->scalars_cell_data,
                                         vtk_file->num_scalars_cell_data *
                                         sizeof(*(vtk_file->scalars_cell_data)));

   size_t data_size = num_cells;

   switch(dt) {
      case(INT) :
         data_size *= sizeof(int);
         break;
      case(UINT) :
         data_size *= sizeof(unsigned);
         break;
      case(FLOAT) :
         data_size *= sizeof(float);
         break;
      case(DOUBLE) :
         data_size *= sizeof(double);
         break;
   }

   vtk_file->scalars_cell_data[scalar_index].dt = dt;
   vtk_file->scalars_cell_data[scalar_index].data = malloc(data_size);
   memcpy(vtk_file->scalars_cell_data[scalar_index].data, scalars, data_size);
   vtk_file->scalars_cell_data[scalar_index].name = malloc((strlen(name) + 1));
   memcpy(vtk_file->scalars_cell_data[scalar_index].name, name, strlen(name) + 1);
}

void vtk_write_cell_scalars_uint(VTK_FILE * vtk_file, unsigned * scalars,
                                 unsigned num_cells, char * name) {

   vtk_write_cell_scalars(vtk_file, scalars, num_cells, name, UINT);
}

void vtk_write_cell_scalars_int(VTK_FILE * vtk_file, int * scalars,
                                unsigned num_cells, char * name) {

   vtk_write_cell_scalars(vtk_file, scalars, num_cells, name, INT);
}

void vtk_write_cell_scalars_float(VTK_FILE * vtk_file, float * scalars,
                                  unsigned num_cells, char * name) {

   vtk_write_cell_scalars(vtk_file, scalars, num_cells, name, FLOAT);
}

void vtk_write_cell_scalars_double(VTK_FILE * vtk_file, double * scalars,
                                   unsigned num_cells, char * name) {

   vtk_write_cell_scalars(vtk_file, scalars, num_cells, name, DOUBLE);
}

static void vtk_flush_scalar_cell_data(VTK_FILE * vtk_file) {

   FILE * file = vtk_file->file;

   fprintf(file, "CELL_DATA %d\n", vtk_file->num_cells);

   fprintf(file, "SCALARS cell_ids int 1\n");
   fprintf(file, "LOOKUP_TABLE default\n");
   for (int i = 0; i < vtk_file->num_cells; ++i) {
#ifdef WRITE_ASCII
      fprintf(file, "%d\n", i);
#else
      fwrite(&i, sizeof(i), 1, file);
#endif
   }
#ifndef WRITE_ASCII
   fprintf(file, "\n");
#endif

   for (int i = 0; i < vtk_file->num_scalars_cell_data; ++i) {

      fprintf(file, "SCALARS %s %s 1\n", vtk_file->scalars_cell_data[i].name,
              scalars_dt_names[vtk_file->scalars_cell_data[i].dt]);
      fprintf(file, "LOOKUP_TABLE default\n");

      for (int j = 0; j < vtk_file->num_cells; ++j) {
#ifdef WRITE_ASCII
         switch (vtk_file->scalars_cell_data[i].dt) {

            case (INT) :
               fprintf(file, "%d\n", ((int*)(vtk_file->scalars_cell_data[i].data))[j]);
               break;
            case (UINT) :
               fprintf(file, "%d\n", ((unsigned*)(vtk_file->scalars_cell_data[i].data))[j]);
               break;
            case (FLOAT) :
               fprintf(file, "%f\n", ((float*)(vtk_file->scalars_cell_data[i].data))[j]);
               break;
            case (DOUBLE):
               fprintf(file, "%lf\n", ((double*)(vtk_file->scalars_cell_data[i].data))[j]);
               break;
         }
#else
         switch (vtk_file->scalars_cell_data[i].dt) {

            case (INT) :
               fwrite(vtk_file->scalars_cell_data[i].data, sizeof(int), num_cells, file);
               break;
            case (UINT) :
               fwrite(vtk_file->scalars_cell_data[i].data, sizeof(unsigned), num_cells, file);
               break;
            case (FLOAT) :
               fwrite(vtk_file->scalars_cell_data[i].data, sizeof(float), num_cells, file);
               break;
            case (DOUBLE):
               fwrite(vtk_file->scalars_cell_data[i].data, sizeof(double), num_cells, file);
               break;
         }
         fprintf(file, "\n");
#endif
      }
      free(vtk_file->scalars_cell_data[i].data);
      free(vtk_file->scalars_cell_data[i].name);
   }
}

void vtk_close(VTK_FILE * vtk_file) {

   FILE * file = vtk_file->file;

   vtk_flush_scalar_cell_data(vtk_file);
   free(vtk_file->scalars_cell_data);

   fclose(file);

   free(vtk_file);
}
