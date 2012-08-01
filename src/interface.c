#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "communicator.h"
#include "component.h"
#include "domain.h"
#include "event.h"
#include "points.h"
#include "mask.h"
#include "fields.h"
#include "field_interpolation.h"
#include "interface.h"
#include "utils.h"
#include "dep_list.h"
#include "grid.h"
#include "grid_unstruct.h"
#include "grid_reg2d.h"
#include "search.h"

struct pre_subdomain {

   char * name;
   struct grid * grid;
   struct global_mapping corner; // contains mapping information
   struct global_mapping cell;   // contains mapping information
   struct global_mapping edge;   // contains mapping information
};

union subdomain_union {

   struct pre_subdomain pre;
   struct subdomain final;
};

struct temp_subdomain {

   union subdomain_union data;
   unsigned is_final;
};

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

#ifdef USE_MPI

/* internal routine to serve the Fortran interface */

     void get_localcomm ( MPI_Fint *comm, int comp_id ) {

       struct component * component;

       int ierr, ierror;

       MPI_Comm comm_local;

       /* replace with communicator generated within init_comp */

       component = unique_id_to_pointer(comp_id);

       ierr = MPI_Comm_dup ( component->communicator, &comm_local );

       if ( ierr != MPI_SUCCESS ) {
         ierror = MPI_Error_string ( ierr, err_string, &err_len );
         printf  ( "Error in MPI_Inititialized %s \n", err_string );
       }

       MPI_Fint commf = MPI_Comm_c2f(comm_local);

       *comm = commf;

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
                               char const * subdomain_name,
                               int * subdomain_id ) {

       struct temp_subdomain * subdomain;

       subdomain = malloc(1 * sizeof(*subdomain));

       subdomain->is_final = 1 == 0;
       subdomain->data.pre.name = malloc((strlen(subdomain_name) + 1) * sizeof(*(subdomain->data.pre.name)));
       strcpy(subdomain->data.pre.name, subdomain_name);
       subdomain->data.pre.grid = malloc(1 * sizeof(*(subdomain->data.pre.grid)));

       subdomain->data.pre.corner.global_ids   = NULL;
       subdomain->data.pre.corner.global_ranks = NULL;
       subdomain->data.pre.cell.global_ids     = NULL;
       subdomain->data.pre.cell.global_ranks   = NULL;
       subdomain->data.pre.edge.global_ids     = NULL;
       subdomain->data.pre.edge.global_ranks   = NULL;

       // initialise the rest of the grid structure

       init_grid(subdomain->data.pre.grid);

       // add component - grid link

       add_grid_to_component(unique_id_to_pointer(comp_id), subdomain->data.pre.grid);
       *subdomain_id = pointer_to_unique_id(subdomain);

       return;
     }

/* -------------------------------------------------------------------------------- */

     void yac_cconnect_subdomains ( int const nbr_subdomain_ids,
                                    int const * subdomain_ids,
                                    int * domain_id ) {

       if (nbr_subdomain_ids <= 0)
         abort_message ( "ERROR: subdomain index out of range.", __FILE__, __LINE__ );

       int i;

       struct temp_subdomain * curr_subdomain;
       struct subdomain ** subdomains;

       subdomains = malloc(nbr_subdomain_ids * sizeof(*subdomains));

       curr_subdomain = unique_id_to_pointer(subdomain_ids[0]);

       char * domain_name;

       domain_name = curr_subdomain->data.pre.name;

       if (curr_subdomain->is_final)
         abort_message ( "ERROR: Subdomain used for more than one domain.", __FILE__, __LINE__ );

       subdomains[0] = (struct subdomain*)&(curr_subdomain->data);

       // TODO: We will need to create a real domain communicator which only
       //       contains the processes that have a part of this domain.
       struct communicator * domain_comm;

       domain_comm = malloc(1 * sizeof(*domain_comm));

       for (i = 1; i < nbr_subdomain_ids; i++ ) {

         curr_subdomain = unique_id_to_pointer(subdomain_ids[i]);
         subdomains[i] = (struct subdomain*)&(curr_subdomain->data);

         if (strcmp(domain_name, curr_subdomain->data.pre.name))
            abort_message ( "ERROR: global grid IDs do not match.", __FILE__, __LINE__ );

         if (curr_subdomain->is_final)
            abort_message ("Subdomain used for more than one domain.", __FILE__, __LINE__ );

         free(curr_subdomain->data.pre.name);
         curr_subdomain->is_final = 1 == 1;

         init_subdomain_unstruct( (struct subdomain*)&(curr_subdomain->data.final),
                                  curr_subdomain->data.pre.grid, *domain_comm,
                                  curr_subdomain->data.pre.corner.global_ids,
                                  curr_subdomain->data.pre.corner.global_ranks,
                                  curr_subdomain->data.pre.cell.global_ids,
                                  curr_subdomain->data.pre.cell.global_ranks,
                                  curr_subdomain->data.pre.edge.global_ids,
                                  curr_subdomain->data.pre.edge.global_ranks
                                );
       }

       // routines to connect the grids

       struct domain * domain;

       domain = malloc(1 * sizeof(*domain));

       init_domain(domain, domain_comm, subdomains, nbr_subdomain_ids, domain_name );

       // TODO: this call should be moved to a dedicated enddef routine for the
       //       initialisation process

       enddef_domain(domain);

       free(domain_name);

       *domain_id = pointer_to_unique_id(domain);

       return;
     }

/* -------------------------------------------------------------------------------- */

     void yac_cdef_points_reg2d ( int const subdomain_id,
                                  int const *nbr_points,
                                  int const located,
                                  double const *x_points,
                                  double const *y_points,
                                  int *point_id ) {

       struct temp_subdomain * subdomain;
       enum location location;

       subdomain = unique_id_to_pointer(subdomain_id);

       unsigned point_array_size[2];

       location = get_location(located);

       if (subdomain->is_final)
         get_coordinate_array_sizes(subdomain->data.final.grid, location, point_array_size);
      else
         get_coordinate_array_sizes(subdomain->data.pre.grid, location, point_array_size);

       double * user_x_points;
       double * user_y_points;

       user_x_points = malloc( nbr_points[0] * sizeof (user_x_points[0]));
       user_y_points = malloc( nbr_points[1] * sizeof (user_y_points[0]));

       memcpy(user_x_points, x_points, nbr_points[0] * sizeof(user_x_points[0]));
       memcpy(user_y_points, y_points, nbr_points[1] * sizeof(user_y_points[0]));

       struct points * points;

       points = malloc(1 * sizeof(points[0]));

       if (subdomain->is_final)
         init_points(points, subdomain->data.final.grid, location, user_x_points, user_y_points);
      else
         init_points(points, subdomain->data.pre.grid, location, user_x_points, user_y_points);

       *point_id = pointer_to_unique_id(points);

       return;
     }

/* -------------------------------------------------------------------------------- */

     void yac_cdef_points_unstruct ( int const subdomain_id,
                                     int const nbr_points,
                                     int const located,
                                     double const *x_points,
                                     double const *y_points,
                                     int *point_id ) {

       struct temp_subdomain * subdomain;
       enum location location;

       subdomain = unique_id_to_pointer(subdomain_id);

       unsigned point_array_size[2];

       location = get_location(located);

       if (subdomain->is_final)
         get_coordinate_array_sizes(subdomain->data.final.grid, location, point_array_size);
      else
         get_coordinate_array_sizes(subdomain->data.pre.grid, location, point_array_size);

       double * user_x_points;
       double * user_y_points;

       user_x_points = malloc( nbr_points * sizeof (user_x_points[0]));
       user_y_points = malloc( nbr_points * sizeof (user_y_points[0]));

       memcpy(user_x_points, x_points, nbr_points * sizeof(user_x_points[0]));
       memcpy(user_y_points, y_points, nbr_points * sizeof(user_y_points[0]));

       struct points * points;

       points = malloc(1 * sizeof(points[0]));

       if (subdomain->is_final)
         init_points(points, subdomain->data.final.grid, location, user_x_points, user_y_points);
      else
         init_points(points, subdomain->data.pre.grid, location, user_x_points, user_y_points);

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

       struct temp_subdomain * subdomain;

       subdomain = unique_id_to_pointer(subdomain_id);

       if (subdomain->is_final)
         abort_message( "Domain was built before grid definition was finished.", __FILE__, __LINE__ );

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

       init_unstruct_grid ( subdomain->data.pre.grid,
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

       struct temp_subdomain * subdomain;

       subdomain = unique_id_to_pointer(subdomain_id);

       if (subdomain->is_final)
         abort_message ( "Domain was built before grid definition was finished.", __FILE__, __LINE__ );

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

       init_reg2d_grid ( subdomain->data.pre.grid,
                         user_x_vertices,
                         user_y_vertices,
                         user_nbr_cells,
                         user_cyclic);

       return;
     }

/* -------------------------------------------------------------------------------- */

     void yac_cdef_mask ( int const * mask_data,
                          int points_id,
                          int * mask_id ) {
       
       struct mask * mask;
       struct points * points;

       points = (struct points*)unique_id_to_pointer(points_id);

       mask = malloc(1 * sizeof (*mask) );
       init_mask (mask, (unsigned const *)mask_data, points);

       *mask_id = pointer_to_unique_id(mask);

       return;
     }

/* -------------------------------------------------------------------------------- */

     void yac_cdef_point_connectivity ( int const point_id,
                                        int const nbr_points,
                                        int const * nbr_connections,
                                        int const nbr_entries,
                                        int const * point_connectivity ) {

       return;
     }

/* -------------------------------------------------------------------------------- */

     void yac_cdef_index_location ( int const subdomain_id,
                                    int const nbr_entries,
                                    int const location,
                                    int const * global_index,
                                    int const * global_index_rank ) {

       struct temp_subdomain * subdomain;

       subdomain = unique_id_to_pointer(subdomain_id);

       if (subdomain->is_final)
         abort_message ( "Domain was built before global id definition was finished.", __FILE__, __LINE__ );

       switch (location) {

          case (CORNER):

             if (subdomain->data.pre.corner.global_ids != NULL)
                free(subdomain->data.pre.corner.global_ids);
             if (subdomain->data.pre.corner.global_ranks != NULL)
                free(subdomain->data.pre.corner.global_ranks);
             subdomain->data.pre.corner.global_ids   = malloc ( nbr_entries * sizeof(subdomain->data.pre.corner.global_ids[0]) );
             subdomain->data.pre.corner.global_ranks = malloc ( nbr_entries * sizeof(subdomain->data.pre.corner.global_ranks[0]) );

             memcpy ( subdomain->data.pre.corner.global_ids,
                      global_index,
                      nbr_entries * sizeof(subdomain->data.pre.corner.global_ids[0]) );

             memcpy ( subdomain->data.pre.corner.global_ranks,
                      global_index,
                      nbr_entries * sizeof(subdomain->data.pre.corner.global_ranks[0]) );
             break;

          case (CELL):

             if (subdomain->data.pre.cell.global_ids != NULL)
                free(subdomain->data.pre.cell.global_ids);
             if (subdomain->data.pre.cell.global_ranks != NULL)
                free(subdomain->data.pre.cell.global_ranks);
             subdomain->data.pre.cell.global_ids   = malloc ( nbr_entries * sizeof(subdomain->data.pre.cell.global_ids[0]) );
             subdomain->data.pre.cell.global_ranks = malloc ( nbr_entries * sizeof(subdomain->data.pre.cell.global_ranks[0]) );

             memcpy ( subdomain->data.pre.cell.global_ids,
                      global_index,
                      nbr_entries * sizeof(subdomain->data.pre.cell.global_ids[0]) );

             memcpy ( subdomain->data.pre.cell.global_ranks,
                      global_index,
                      nbr_entries * sizeof(subdomain->data.pre.cell.global_ranks[0]) );
             break;

          case (EDGE):

             if (subdomain->data.pre.edge.global_ids != NULL)
                free(subdomain->data.pre.edge.global_ids);
             if (subdomain->data.pre.edge.global_ranks != NULL)
                free(subdomain->data.pre.edge.global_ranks);
             subdomain->data.pre.edge.global_ids   = malloc ( nbr_entries * sizeof(subdomain->data.pre.edge.global_ids[0]) );
             subdomain->data.pre.edge.global_ranks = malloc ( nbr_entries * sizeof(subdomain->data.pre.edge.global_ranks[0]) );

             memcpy ( subdomain->data.pre.edge.global_ids,
                      global_index,
                      nbr_entries * sizeof(subdomain->data.pre.edge.global_ids[0]) );

             memcpy ( subdomain->data.pre.edge.global_ranks,
                      global_index,
                      nbr_entries * sizeof(subdomain->data.pre.edge.global_ranks[0]) );
             break;
       }

       return;
     }

/* -------------------------------------------------------------------------------- */

     void yac_cdef_field ( char const * name,
                           int const component_id,
                           int const domain_id,
                           int const * point_ids,
                           int const * mask_ids,
                           int num_points_per_subdomain,
                           int * field_id ) {

       unsigned i;
       int j;

       struct domain * domain;
       domain = unique_id_to_pointer(domain_id);

       // allocate memory for one coupling field

       struct coupling_field * cpl_field;
       cpl_field = malloc(1 * sizeof (*cpl_field));
       *field_id = pointer_to_unique_id(cpl_field);

       // make a copy of provided data

       char * field_name;
       field_name = malloc((strlen(name) + 1) * sizeof(*field_name));
       strcpy(field_name,name);

       unsigned nbr_subdomains;
       nbr_subdomains = get_num_subdomains(domain);

       struct points *** points;

       if (point_ids != NULL) {
          points = malloc(nbr_subdomains * sizeof(*points));
          for (i = 0; i < nbr_subdomains; ++i) {
             points[i] = malloc(num_points_per_subdomain * sizeof(**points));
             for (j = 0; j < num_points_per_subdomain; ++i)
               points[i][j] =
                  unique_id_to_pointer(point_ids[i * num_points_per_subdomain + j]);
          }
       } else {
          points = NULL;
       }

       struct mask *** masks;

       if (mask_ids != NULL) {
          masks = malloc(nbr_subdomains * sizeof(*masks));
          for (i = 0; i < nbr_subdomains; ++i) {
             masks[i] = malloc(num_points_per_subdomain * sizeof(**points));
             for (j = 0; j < num_points_per_subdomain; ++j)
               masks[i][j] =
                  unique_id_to_pointer(mask_ids[i * num_points_per_subdomain + j]);
          }
       } else {
          masks = NULL;
       }

       // initialise the field structure

       init_coupling_field ( cpl_field, field_name, component_id, domain,
                             points, masks, num_points_per_subdomain );
     }

/* -------------------------------------------------------------------------------- */

     void yac_cget ( int const field_id,
                     int const nbr_hor_points,
                     int const nbr_vrt_bundles,
                     double **recv_field,  // recv_field[nSubdomains][Points]
                     int    *info,
                     int    *ierr ) {

       struct field_interpolation *interpolation;
       struct coupling_field *cpl_field;

       *ierr = 1;
       *info = 0;

       cpl_field = unique_id_to_pointer(field_id);
       interpolation = unique_id_to_pointer(cpl_field->interpolation_id);

       get_field ( interpolation, recv_field );

       *ierr = 0;
       return;
     }

/* -------------------------------------------------------------------------------- */

     void yac_cput ( int const field_id,
                     int const nbr_hor_points,
                     int const nbr_vrt_bundles,
                     double ***send_field,   // send_field[nSubdomains][nPointSets][Points]
                     int    *ierr ) {

       double ***send_buffer;

       struct field_interpolation *interpolation;
       struct coupling_field *cpl_field;

       *ierr = -1;

       int i, j, m;

       int num_subdomains;
       int num_pointsets;
       int *num_points;

       static int lag;
       static int action;
       static int coupling   = 0;
       static int end_of_run = 0;

       double weight;

       cpl_field = unique_id_to_pointer(field_id);

       num_subdomains = get_num_subdomains(cpl_field->domain);
       num_pointsets  = get_num_points_per_subdomain(*cpl_field);

       num_points     = malloc(num_subdomains * num_pointsets * sizeof(*num_points));

       for ( i = 0; i < num_subdomains; i++) {
         for ( j = 0; j < num_pointsets; j++ ) {
           num_points[i*num_pointsets+j] = get_data_size(*(cpl_field->points[i][j]));
         }
       }

       /* --------------------------------------------------------------------
          Accumulation
          -------------------------------------------------------------------- */

       if ( get_event_time_operation(cpl_field->event_id) != INSTANT ) {

         if ( cpl_field->send_field_acc == NULL ) {

           /* Allocate memory for the accumulation */

           cpl_field->send_field_acc = malloc ( num_subdomains * sizeof(*(cpl_field->send_field_acc)) );
           if ( cpl_field->send_field_acc == NULL ) return;

           for ( i = 0; i < num_subdomains; i++) {
             cpl_field->send_field_acc[i] = malloc ( num_pointsets * sizeof(*(cpl_field->send_field_acc)) );
             if ( cpl_field->send_field_acc[i] == NULL ) return;

             for ( j = 0; j < num_pointsets; j++ ) {
               cpl_field->send_field_acc[i][j] = malloc ( num_points[i*num_pointsets+j] * sizeof(*(cpl_field->send_field_acc)) );
                 if ( cpl_field->send_field_acc[i] == NULL ) return;
             }
           }

           /* Initialise memory for the accumulation */

           cpl_field->time_accumulation_count = 0;

           for ( i = 0; i < num_subdomains; i++) {
             for ( j = 0; j < num_pointsets; j++ ) {
               for ( m = 0; m < num_points[i*num_pointsets+j]; m++ ) {
                 cpl_field->send_field_acc[i][j][m] = 0.0;
               }
             }
           }
         }

         cpl_field->time_accumulation_count++;

         for ( i = 0; i < num_subdomains; i++) {
           for ( j = 0; j < num_pointsets; j++ ) {
             for ( m = 0; m < num_points[i*num_pointsets+j]; m++ ) {
               cpl_field->send_field_acc[i][j][m] += send_field[i][j][m];
             }
           }
         }

       }

       /* --------------------------------------------------------------------
          Check event
          -------------------------------------------------------------------- */

       action = event_check   ( cpl_field->event_id );
       lag    = get_event_lag ( cpl_field->event_id );

       if ( action == COUPLING && end_of_run == 1 && lag > 0 ) coupling = 0;

       if ( action == NONE ) return;

       /* --------------------------------------------------------------------
          Allocate memory for the send buffer
          -------------------------------------------------------------------- */

       send_buffer = malloc ( num_subdomains * sizeof(*(send_buffer)) );
       if ( send_buffer == NULL ) return;

       for ( i = 0; i < num_subdomains; i++) {
         send_buffer[i] = malloc ( num_pointsets * sizeof(*(send_buffer)) );
         if ( send_buffer[i] == NULL ) return;

         for ( j = 0; j < num_pointsets; j++ ) {
           send_buffer[i][j] = malloc ( num_points[i*num_pointsets+j] * sizeof(*(send_buffer)) );
           if ( send_buffer[i] == NULL ) return;
         }
       }

       if ( get_event_time_operation(cpl_field->event_id) == INSTANT ) {
         for ( i = 0; i < num_subdomains; i++) {
           for ( j = 0; j < num_pointsets; j++ ) {
             for ( m = 0; m < num_points[i*num_pointsets+j]; m++ ) {
               send_buffer[i][j][m] = send_field[i][j][m];
             }
           }
         }
       }

       else {

         if ( get_event_time_operation(cpl_field->event_id) == AVERAGE )
           weight = 1.0 / cpl_field->time_accumulation_count;
         else
           weight = 1.0;

         for ( i = 0; i < num_subdomains; i++) {
           for ( j = 0; j < num_pointsets; j++ ) {
             for ( m = 0; m < num_points[i*num_pointsets+j]; m++ ) {
               send_buffer[i][j][m] = weight * cpl_field->send_field_acc[i][j][m];
             }
           }
         }
       }

       /* --------------------------------------------------------------------
          Apply interpolation and send away
          -------------------------------------------------------------------- */

       interpolation = unique_id_to_pointer(cpl_field->interpolation_id);

       put_field ( interpolation, send_buffer );

       for ( j = 0; j < num_pointsets; j++ ) {
         for ( m = 0; m < num_points[i*num_pointsets+j]; m++ ) {
           free(send_buffer[j][m]);
         }
         free(send_buffer[j]);
       }

       /* --------------------------------------------------------------------
          Initialise memory for the next accumulation
          -------------------------------------------------------------------- */

	 if ( get_event_time_operation(cpl_field->event_id) != INSTANT ) {

	   cpl_field->time_accumulation_count = 0;

	   for ( i = 0; i < num_subdomains; i++) {
	     for ( j = 0; j < num_pointsets; j++ ) {
	       for ( m = 0; m < num_points[i*num_pointsets+j]; m++ ) {
		 cpl_field->send_field_acc[i][j][m] = 0.0;
	       }
	     }
	   }
	 }

       /* --------------------------------------------------------------------
          Clean up and return
          -------------------------------------------------------------------- */

       free (send_buffer);
       free (num_points);

       *ierr = 0;
       return;
     }

/* -------------------------------------------------------------------------------- */

void yac_csearch ( int nbr_comps,
                   int * comp_ids,
                   int nbr_fields,
                   int * field_ids,
                   int * ierror ) {

  *ierror = start_search ( nbr_comps, comp_ids, nbr_fields, field_ids );
}
