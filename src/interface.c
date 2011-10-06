#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "communicator.h"
#include "component.h"
#include "domain.h"
#include "points.h"
#include "mask.h"
#include "fields.h"
#include "exchange.h"
#include "interface.h"
#include "utils.h"

     void yac_cinit () {
       yac_init();
       return;
     }

/* -------------------------------------------------------------------------------- */

     void yac_cfinalize () {
       yac_finalize();
       return;
     }

/* -------------------------------------------------------------------------------- */

     void yac_csearch () {
       yac_search();
       return;
     }

/* -------------------------------------------------------------------------------- */

#ifdef __with_MPI

/* internal routine to serve the Fortran interface */

     void get_localcomm ( MPI_Fint *comm, int comp_id ) {

       struct component * component;

       /* replace with communicator generated within init_comp */

       component = unique_id_to_pointer(comp_id);

       MPI_Comm comm_local = component->communicator;

       int commf = MPI_Comm_c2f(comm_local);

       comm = &commf;

       return;
     }

/* c interface routine */

     void yac_cget_localcomm ( MPI_Comm *comm, int comp_id ) {

       /* replace with communicator generated within init_comp */

       struct component * component;

       component = unique_id_to_pointer(comp_id);

       comm = &(component->communicator);

       return;
     }


#else

/* internal routine to serve the Fortran interface */

     void get_localcomm ( int *comm, int comp_id ) {

       comm = 0;

       return;
     }

/* c interface routine */

     void yac_cget_localcomm ( int * comm, int comp_id ) {

       /* replace with communicator generated within init_comp */

       comm = 0;

       return;
     }

#endif

/* -------------------------------------------------------------------------------- */

     void yac_cdef_comp ( char const * comp_name, int * comp_id ) {

       struct component * component;

       // allocate memory for one component

       component = malloc(1 * sizeof (*component) );

       // initialises component

       init_component(component, comp_name);

       // generate a comp_id

       *comp_id = pointer_to_unique_id(component);

     }

/* -------------------------------------------------------------------------------- */

     void yac_cdef_subdomain ( int const comp_id,
                               char const * grid_name,
                               int * subdomain_id ) {

       unsigned name_length;
       struct subdomain * subdomain;

       // allocate memory for one subdomain

       subdomain = malloc(1 * sizeof (*subdomain));

       // save grid name and global grid ID

       subdomain->grid = malloc(1 * sizeof (subdomain->grid[0]));

       subdomain->grid->global_grid_id = hash(grid_name);
       name_length = strlen(grid_name);
       subdomain->grid->name = malloc ((name_length + 1) * sizeof(subdomain->grid->name[0]));
       strcpy (subdomain->grid->name, grid_name);

       // initialise the rest of the grid structure

       init_undef_grid(subdomain->grid);

       // add component - grid link

       add_grid_to_component(unique_id_to_pointer(comp_id), subdomain->grid);
       *subdomain_id = pointer_to_unique_id(subdomain);

       return;
     }

/* -------------------------------------------------------------------------------- */

     void yac_cconnect_grids ( int const nbr_subdomain_ids, int const *subdomain_ids ) {

       int global_grid_id;
       int i;
       int j;

       struct domain domain;

       struct subdomain * subdomain;
       struct subdomain * subdomains[nbr_subdomain_ids];
       struct communicator comm;

       subdomain = unique_id_to_pointer(subdomain_ids[0]);
       global_grid_id = subdomain->grid->global_grid_id;

       for ( i = 1; i < nbr_subdomain_ids; i++ ) {
         subdomain = subdomain+i;
         subdomain = unique_id_to_pointer(subdomain_ids[i]);
         if ( subdomain->grid->global_grid_id != global_grid_id ) {
           printf ("global grid IDs do not match!\n");
         }
       }

       // routines to connect the grids

       subdomain = subdomain - nbr_subdomain_ids;

       for ( i = 0; i < nbr_subdomain_ids; i++ ) {

         subdomain = unique_id_to_pointer(subdomain_ids[0]);

         init_subdomain_unstruct( &subdomain[i], subdomain->grid, comm,
                                  NULL, /* global_corner_ids */
                                  NULL, /* corner_is_on_rank */
                                  NULL, /* global_cell_ids   */
                                  NULL, /* cell_is_on_rank   */
                                  NULL, /* global_edge_ids   */
                                  NULL  /* edge_is_on_rank   */
                                  );

         subdomains[i] = subdomain+i;

       }

       init_domain(&domain, &comm, subdomains, nbr_subdomain_ids, subdomain[0].grid->name );
       enddef_domain(&domain);

       return;
     }

/* -------------------------------------------------------------------------------- */

     void yac_cdef_points_reg2d ( int const subdomain_id,
                                  int const *nbr_points,
                                  int const location,
                                  double const *x_points,
                                  double const *y_points,
                                  int *point_id ) {

       struct subdomain * subdomain;

       subdomain = unique_id_to_pointer(subdomain_id);

       unsigned point_array_size[2];

       get_coordinate_array_sizes(*subdomain->grid, location, point_array_size);

       double * user_x_points;
       double * user_y_points;

       user_x_points = malloc(point_array_size[0] * sizeof (user_x_points[0]));
       user_y_points = malloc(point_array_size[1] * sizeof (user_y_points[0]));

       memcpy(user_x_points, x_points, point_array_size[0] * sizeof(user_x_points[0]));
       memcpy(user_y_points, y_points, point_array_size[1] * sizeof(user_y_points[0]));

       struct points * points;

       points = malloc(1 * sizeof(points[0]));

       init_points(points, subdomain->grid, location, user_x_points, user_y_points);

       *point_id = pointer_to_unique_id(points);

       return;
     }

/* -------------------------------------------------------------------------------- */

     void yac_cdef_points_unstruct ( int const subdomain_id,
                                     int const nbr_points,
                                     int const location,
                                     double const *x_points,
                                     double const *y_points,
                                     int *point_id ) {

       struct subdomain * subdomain;

       subdomain = unique_id_to_pointer(subdomain_id);

       unsigned point_array_size[2];

       get_coordinate_array_sizes(*subdomain->grid, location, point_array_size);

       double * user_x_points;
       double * user_y_points;

       user_x_points = malloc(point_array_size[0] * sizeof (user_x_points[0]));
       user_y_points = malloc(point_array_size[1] * sizeof (user_y_points[0]));

       memcpy(user_x_points, x_points, point_array_size[0] * sizeof(user_x_points[0]));
       memcpy(user_y_points, y_points, point_array_size[1] * sizeof(user_y_points[0]));

       struct points * points;

       points = malloc(1 * sizeof(points[0]));

       init_points(points, subdomain->grid, location, user_x_points, user_y_points);

       *point_id = pointer_to_unique_id(points);

       return;
     }

/* -------------------------------------------------------------------------------- */

     void yac_cdef_elements_unstruct ( int const subdomain_id,
                                       int const nbr_vertices,
                                       int const nbr_cells,
                                       int *num_vertices_per_cell_in,
                                       double *x_vertices,
                                       double *y_vertices,
                                       int *cell_to_vertex_in ) {
       int i;
       int len;

       double *user_x_vertices;
       double *user_y_vertices;

       unsigned int *num_vertices_per_cell;
       unsigned int *cell_to_vertex_dep;

       struct dep_list cell_to_vertex;

       struct subdomain * subdomain;

       subdomain = unique_id_to_pointer(subdomain_id);

       /* store connectivity data data */

       num_vertices_per_cell = (unsigned *)num_vertices_per_cell_in;

       len = 0;

       for ( i=0; i < nbr_cells; i++ ) {
          len = len + num_vertices_per_cell_in[i];
       }

       num_vertices_per_cell = malloc ( nbr_cells * sizeof (num_vertices_per_cell[0]) );
       cell_to_vertex_dep = malloc ( len * sizeof (cell_to_vertex_dep[0]) );

       memcpy(cell_to_vertex_dep, cell_to_vertex_in,
              len * sizeof (cell_to_vertex_dep[0]));
       memcpy(num_vertices_per_cell, num_vertices_per_cell_in,
              nbr_cells * sizeof (num_vertices_per_cell[0]));

       init_dep_list ( &cell_to_vertex );

       set_dependencies ( &cell_to_vertex,
                          nbr_cells,
                          num_vertices_per_cell,
                          cell_to_vertex_dep );

       /* store vertex coordinates */

       user_x_vertices = malloc( nbr_vertices * sizeof (*user_x_vertices) );
       user_y_vertices = malloc( nbr_vertices * sizeof (*user_y_vertices) );

       memcpy(user_x_vertices, x_vertices,
              nbr_vertices * sizeof (user_x_vertices[0]));
       memcpy(user_y_vertices, y_vertices,
              nbr_vertices * sizeof (user_y_vertices[0]));

       init_unstruct_grid ( subdomain->grid,
                            user_x_vertices,
                            user_y_vertices,
                            nbr_vertices,
                            cell_to_vertex);
       return;
     }

/* -------------------------------------------------------------------------------- */

     void yac_cdef_elements_reg2d ( int const subdomain_id,
                                    int const nbr_vertices[2],
                                    int const cyclic[2],
                                    double *x_vertices,
                                    double *y_vertices ) {

       struct subdomain * subdomain;

       subdomain = unique_id_to_pointer(subdomain_id);

       double *user_x_vertices;
       double *user_y_vertices;
       unsigned user_nbr_cells[2];
       unsigned user_cyclic[2];

       user_nbr_cells[0] = (unsigned)nbr_vertices[0];
       user_nbr_cells[1] = (unsigned)nbr_vertices[1];
       user_cyclic[0] = (unsigned)cyclic[0];
       user_cyclic[1] = (unsigned)cyclic[1];

       /* store vertex coordinates */

       user_x_vertices = malloc( nbr_vertices[0] * sizeof (*user_x_vertices) );
       user_y_vertices = malloc( nbr_vertices[1] * sizeof (*user_y_vertices) );

       memcpy(user_x_vertices, x_vertices,
              nbr_vertices[0] * sizeof (user_x_vertices[0]));
       memcpy(user_y_vertices, y_vertices,
              nbr_vertices[1] * sizeof (user_y_vertices[0]));

       init_reg2d_grid ( subdomain->grid,
                         user_x_vertices,
                         user_y_vertices,
                         user_nbr_cells,
                         user_cyclic);

       return;
     }

/* -------------------------------------------------------------------------------- */

     void yac_cdef_cell_mask ( int const nbr_cells,
                               int const * mask_data,
                               int * mask_id ) {
       
       struct mask * mask;

       mask = malloc(1 * sizeof (*mask) );
       init_mask (mask, SOURCE, CELL, (unsigned const *)mask_data);

       *mask_id = pointer_to_unique_id(mask);

       return;
     }


/* -------------------------------------------------------------------------------- */

     void yac_cdef_point_mask ( int const nbr_points,
                                int const * mask_data,
                                int * mask_id ) {
       struct mask * mask;

       mask = malloc(1 * sizeof (*mask) );
       init_mask (mask, SOURCE, CORNER, (unsigned const *)mask_data);

       *mask_id = pointer_to_unique_id(mask);

       return;
     }


/* -------------------------------------------------------------------------------- */

     void yac_cdef_point_connectivity ( int const point_id,
                                        int const  nbr_points,
                                        int * const nbr_connections,
                                        int const nbr_entries,
                                        int * const point_connectivity ) {

       return;
     }

/* -------------------------------------------------------------------------------- */

     void yac_cdef_process_location ( int const subdomain_id,
                                      int const  nbr_entries,
                                      int * process_location ) {
       struct subdomain * subdomain;

       subdomain = unique_id_to_pointer(subdomain_id);

       subdomain->grid->glob_index_rank = malloc ( nbr_entries * sizeof(subdomain->grid->glob_index_rank[0]) );

       memcpy ( subdomain->grid->glob_index_rank,
                process_location,
                nbr_entries * sizeof(subdomain->grid->glob_index_rank[0]) );

       return;
     }

/* -------------------------------------------------------------------------------- */

     void yac_cdef_field ( char const * name,
                           int const subdomain_id,
                           int const * point_ids,
                           int const * mask_ids,
                           int * field_id ) {

       int nbr_blocks;

       struct subdomain * subdomain;

       struct coupling_field * cpl_field;

       subdomain = unique_id_to_pointer(subdomain_id);

       // allocate memory for one coupling field

       cpl_field = malloc(1 * sizeof (*cpl_field));

       *field_id = pointer_to_unique_id(cpl_field);

       // initialise the field structure with user data

       strcpy(cpl_field->name,name);

       nbr_blocks = subdomain->grid->nbr_blocks;

       cpl_field->point_ids = malloc ( nbr_blocks * sizeof(cpl_field->point_ids[0]) );

       if ( mask_ids != NULL )
          memcpy (cpl_field->mask_ids, mask_ids, nbr_blocks*sizeof(point_ids[0]));

       memcpy (cpl_field->point_ids,point_ids,nbr_blocks*sizeof(point_ids[0]));

       // initialise the rest of the field structure

       init_coupling_field ( cpl_field );

       return;
     }

/* -------------------------------------------------------------------------------- */

     void yac_cget ( int const field_id,
                     int const nbr_hor_points,
                     int const nbr_vrt_bundles,
                     double *recv_field,
                     int    *info,
                     int    *ierr ) {

       *ierr = yac_get ( field_id,
                         nbr_hor_points,
                         nbr_vrt_bundles,
                         recv_field,
                         info );

       return;
     }

/* -------------------------------------------------------------------------------- */

     void yac_cput ( int const field_id,
                     int const nbr_hor_points,
                     int const nbr_vrt_bundles,
                     double *send_field,
                     int    *ierr ) {

       *ierr = yac_put ( field_id,
                         nbr_hor_points,
                         nbr_vrt_bundles,
                         send_field );
       return;
     }

