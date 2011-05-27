#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "interface.h"
#include "component.h"
#include "grid.h"


     void cham_cdef_comp ( const char * comp_name,
                           int * comp_id ) {

       struct component * component;
       int * grid_ids;
       int id;

       // allocate memory for one component

       component = malloc(1 * sizeof (*component) );

       component->name = malloc ( sizeof(char) * strlen(comp_name) );
 
       // store user data

       strcpy(component->name,comp_name);

       // get a pointer to the component struct

       *comp_id = pointer_to_unique_id(component);

       id = *comp_id;

       component->numOfGrids = 1;

       grid_ids = malloc ( component[id].numOfGrids * sizeof(int) );

       grid_ids[0] = 0;

       component->grid_ids[0] = grid_ids[0];

       component[id].numOfGrids = 1;
     }

/* -------------------------------------------------------------------------------- */

     void cham_cdef_grid ( int const comp_id,
                           int const grid_type,
                           const char * grid_name,
                           int const ndim,
                           int * grid_shape,
                           int * grid_id ) {

       struct component * component;
       struct grid * grid;
       int * grid_ids;

       int numOfGrids;
       int i;

       // allocate memory for one grid

       grid = malloc(1 * sizeof (*grid));

       // store user data

       grid->comp_id   = comp_id;
       grid->status    = DECLARED;
       grid->type      = grid_type;
       grid->dimension = ndim;

       grid->shape = malloc ( 2 * ndim *sizeof(grid_shape) );

       for ( i=0; i < ndim; i++ ) {
          grid->shape[2*i] = grid_shape[2*i];     // start index for dimension i+1
          grid->shape[2*i+1] = grid_shape[2*i+1]; // end index for dimension i+1
       }

       // initialise the rest of the grid structure

       init_undef_grid(grid);

       // get a pointer to the grid struct and add grid handle to the list

       *grid_id = pointer_to_unique_id(grid);

       numOfGrids = component[comp_id].numOfGrids;

       if ( numOfGrids != 1 ) {

          grid_ids = malloc (numOfGrids);

          for ( i=0; i < numOfGrids; i++ ) {
            grid_ids[i] = component[comp_id].grid_ids[i];
          }
         
          numOfGrids ++;
         
          grid_ids = realloc ( grid_ids, numOfGrids * sizeof(grid_id) );
         
          for ( i=0; i < numOfGrids-1; i++ ) {
            component[comp_id].grid_ids[i] = grid_ids[i];
          }

          component[comp_id].numOfGrids = numOfGrids;

       }

       component[comp_id].grid_ids[numOfGrids] = *grid_id;


       return;
}

/* -------------------------------------------------------------------------------- */

     void cham_cdef_points ( int const grid_id,
                             int const nbr_points,
                             int const nbr_cells,
                             double const *x_points,
                             double const *y_points,
                             int *point_id ) {

       struct grid * grid;

       grid = unique_id_to_pointer(grid_id);

       *point_id = 1;
       return;
}

/* -------------------------------------------------------------------------------- */

     void cham_cdef_elements ( int const grid_id,
                               int const nbr_vertices,
                               int const nbr_cells,
                               int *num_vertices_per_cell,
                               double *x_vertices,
                               double *y_vertices,
                               int *cell_to_vertex_in ) {
       int i;
       int len;

       double *user_x_vertices;
       double *user_y_vertices;

       unsigned int *nbr_vertices_per_cell;
       unsigned int *cell_to_vertex_dep;

       struct dep_list cell_to_vertex;
       
       struct grid * unstruct_grid;

       unstruct_grid = unique_id_to_pointer(grid_id);

       /* store connectivity data data */
 
       nbr_vertices_per_cell = (unsigned *)num_vertices_per_cell;

       len = 0;

       for ( i=0; i < nbr_cells; i++ ) {
          len = len + num_vertices_per_cell[i];
       }

       cell_to_vertex_dep = malloc ( len * sizeof (cell_to_vertex_dep) );

       for ( i=0; i < len; i++ ) {
          cell_to_vertex_dep[i]  = cell_to_vertex_in[i];
       }

       init_dep_list ( &cell_to_vertex );

       set_dependencies ( &cell_to_vertex,
                          nbr_cells,
                          nbr_vertices_per_cell,
                          cell_to_vertex_dep );

       /* store vertex coordinates */

       user_x_vertices = malloc( nbr_vertices * sizeof (*user_x_vertices) );
       user_y_vertices = malloc( nbr_vertices * sizeof (*user_y_vertices) );

       for ( i=0; i < nbr_cells; i++ ) {
          user_x_vertices[i] = x_vertices[i];
          user_y_vertices[i] = y_vertices[i];
       }

       init_unstruct_grid ( unstruct_grid,
                            user_x_vertices,
                            user_y_vertices,
                            nbr_vertices,
                            cell_to_vertex);
       return;
}

/* -------------------------------------------------------------------------------- */

     void cham_cdef_cell_mask ( int const cell_id,
                                int const nbr_cells,
                                int * const cell_mask,
                                int * mask_id ) {

       *mask_id = 1;

       return;
     }


/* -------------------------------------------------------------------------------- */

     void cham_cdef_point_mask ( int const point_id,
                                 int const nbr_points,
                                 int * const point_mask,
                                 int * mask_id ) {

       *mask_id = 1;
       return;
     }


/* -------------------------------------------------------------------------------- */

     void cham_cdef_point_connectivity ( int const point_id,
                                         int const  nbr_points,
                                         int * const nbr_connections,
                                         int const nbr_entries,
                                         int * const point_connectivity ) {

       return;
     }
