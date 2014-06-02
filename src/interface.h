/**
 * @file interface.h
 * @brief C User Interface
 *
 * ... currently with support of a Fortran user interface via \ref cfortran.h
 *
 * For a detailed description of the Fortran interface please see
 * \ref mo_yac_finterface.F90 and \ref yac_finterface.F90
 *
 * @copyright Copyright  (C)  2013 Moritz Hanke <hanke@dkrz.de>
 *                                 Rene Redler <rene.redler@mpimet.mpg.de>
 *                                 Teresa Holfeld <teresa.holfeld@zmaw.de>
 *
 * @version 1.0
 * @author Moritz Hanke <hanke@dkrz.de>
 *         Rene Redler <rene.redler@mpimet.mpg.de>
 *         Teresa Holfeld <teresa.holfeld@zmaw.de>
 */
/*
 * Keywords:
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler <rene.redler@mpimet.mpg.de>
 *             Teresa Holfeld <teresa.holfeld@zmaw.de>
 * URL: https://redmine.dkrz.de/doc/YAC/html/index.html
 *
 * This file is part of YAC.
 *
 * YAC is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * YAC is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with YAC.  If not, see <http://www.gnu.org/licenses/gpl.txt>.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#ifdef USE_MPI
#include <mpi.h>
#endif
#ifdef __WITHOUT_ISO_C_BINDING
#include "cfortran.h"
#endif


/* -----------------------------------------------------------------------------

    C and Fortran description of the user API

   ----------------------------------------------------------------------------- */

/** Elementary definition of the whole system

*/
     void yac_init ( const char * xml_filename, const char * schema_filename ) ;
     void yac_cinit ( const char * xml_filename, const char * schema_filename );

#ifdef __WITHOUT_ISO_C_BINDING
     FCALLSCSUB2 ( yac_init, YAC_INIT, yac_init, STRING, STRING )
#endif

/* -------------------------------------------------------------------------------- */

/** Finalisation

*/
     void yac_finalize ();
     void yac_cfinalize ();

#ifdef __WITHOUT_ISO_C_BINDING
     FCALLSCSUB0 ( yac_finalize, YAC_FINALIZE, yac_finalize )
#endif

/* -------------------------------------------------------------------------------- */

/** Elementary definition of the component.

     \param comp_name   - name of the component
     \param comp_id     - component Id
*/

     void yac_cdef_comp ( const char * comp_name,
                          int * comp_id );

#ifdef __WITHOUT_ISO_C_BINDING
     FCALLSCSUB2 ( yac_cdef_comp, YAC_CDEF_COMP, yac_cdef_comp, STRING, PINT )
#endif

/* -------------------------------------------------------------------------------- */

/** Providing the local MPI communicator

     \param comp_id            - local component ID (from yac_def_comp), handle to the component struct 
     \param local_communicator - returned local communicator

*/
#ifdef USE_MPI
     void get_localcomm ( MPI_Fint *local_communicator, int comp_id );
#else
     void get_localcomm ( int *local_communicator, int comp_id );
#endif

#ifdef __WITHOUT_ISO_C_BINDING
     FCALLSCSUB2 ( get_localcomm, GET_LOCALCOMM, get_localcomm, PINT, INT )
#endif

#ifdef USE_MPI
     void yac_cget_localcomm ( MPI_Comm *local_communicator, int comp_id );
#else
     void yac_cget_localcomm ( int *local_communicator, int comp_id );
#endif

/* -------------------------------------------------------------------------------- */

/** Elementary definition of the grid.

     \param comp_id        - local component ID (from yac_def_comp), handle to the component struct 
     \param subdomain_name - name of the complete grid
     \param subdomain_id   - returned handle to the subdomain struct
*/

     void yac_cdef_subdomain ( int const comp_id,
                               const char * subdomain_name,
                               int * subdomain_id );

#ifdef __WITHOUT_ISO_C_BINDING
     FCALLSCSUB3 ( yac_cdef_subdomain, YAC_CDEF_SUBDOMAIN, yac_cdef_subdomain, INT, STRING, PINT )
#endif



/* -------------------------------------------------------------------------------- */

/** Connect grid elements

     \param comp_id           - local component ID (from yac_def_comp), handle to the component struct 
     \param nbr_subdomain_ids - number of subdomains that have to be glued together
     \param subdomain_ids     - array of grid id from def_subdomain that have to be glued together
     \param domain_id         -
*/

     void yac_cconnect_subdomains ( int const comp_id,
                                    int const nbr_subdomain_ids,
                                    int const *subdomain_ids,
                                    int * domain_id );

#ifdef __WITHOUT_ISO_C_BINDING
FCALLSCSUB4 ( yac_cconnect_subdomains, YAC_CCONNECT_SUBDOMAINS, yac_cconnect_subdomains, INT, INT, INTV, PINT )
#endif


/* -------------------------------------------------------------------------------- */

/** Definition of a set of points for 2D regular grids.

     \param subdomain_id - handle to the grid struct (returned from yac_cdef_subdomain)
     \param nbr_points   - number of points
     \param location     - location of points [edge|vertex|center]
     \param x_points     - array of point longitudes
     \param y_points     - array of point latitudes
     \param point_id     - returned handle to the points struct
*/

     void yac_cdef_points_reg2d ( int const subdomain_id,
                                  int const *nbr_points,
                                  int const location,
                                  double const *x_points,
                                  double const *y_points,
                                  int *point_id );
#ifdef __WITHOUT_ISO_C_BINDING
     FCALLSCSUB6 ( yac_cdef_points_reg2d, YAC_CDEF_POINTS_REG2D, yac_cdef_points_reg2d, INT, INTV, INT, DOUBLEV, DOUBLEV, PINT )
#endif

/* -------------------------------------------------------------------------------- */
/** Definition of a set of points for 2D unstructured grids.

     \param subdomain_id - handle to the grid struct (returned from yac_cdef_subdomain)
     \param nbr_points   - number of points
     \param location     - location of points [edge|vertex|center]
     \param x_points     - array of point longitudes
     \param y_points     - array of point latitudes
     \param point_id     - returned handle to the points struct
*/

     void yac_cdef_points_unstruct ( int const subdomain_id,
                                     int const nbr_points,
                                     int const location,
                                     double const *x_points,
                                     double const *y_points,
                                     int *point_id );

#ifdef __WITHOUT_ISO_C_BINDING
     FCALLSCSUB6 ( yac_cdef_points_unstruct, YAC_CDEF_POINTS_UNSTRUCT, yac_cdef_points_unstruct, INT, INT, INT, DOUBLEV, DOUBLEV, PINT )
#endif

/* -------------------------------------------------------------------------------- */

/** Definition of a set of elements for an unstructured grid.

     \param subdomain_id             - handle to the grid struct (returned from yac_cdef_subdomain)
     \param nbr_vertices             - number of vertices
     \param nbr_cells                - number of cells
     \param num_vertices_per_cell_in - array containing the number of vertices for each cell
     \param x_vertices               - array of vertex longitudes
     \param y_vertices               - array of vertex latitudes
     \param cell_to_vertex_in        - connectivity of vertices belonging to cells

*/

     void yac_cdef_elements_unstruct ( int const subdomain_id,
                                       int const nbr_vertices,
                                       int const nbr_cells,
                                       int *num_vertices_per_cell_in,
                                       double *x_vertices,
                                       double *y_vertices,
                                       int *cell_to_vertex_in );
#ifdef __WITHOUT_ISO_C_BINDING
FCALLSCSUB7 ( yac_cdef_elements_unstruct, YAC_CDEF_ELEMENTS_UNSTRUCT, yac_cdef_elements_unstruct, INT, INT, INT, INTV, DOUBLEV, DOUBLEV, INTV )
#endif

/* -------------------------------------------------------------------------------- */

/** Definition of a set of elements for a 2d regular grid.

     \param subdomain_id          - handle to the grid struct (returned from yac_cdef_subdomain)
     \param nbr_cells             - 2d array containing the number of cells in each dimension
     \param cyclic                - 2d array containing information about cyclic behaviour in each dimension
     \param x_vertices            - array of vertex longitudes
     \param y_vertices            - array of vertex latitudes

*/
     void yac_cdef_elements_reg2d ( int const subdomain_id,
                                    int const nbr_cells[2],
                                    int const cyclic[2],
                                    double *x_vertices,
                                    double *y_vertices );

#ifdef __WITHOUT_ISO_C_BINDING
FCALLSCSUB5 ( yac_cdef_elements_reg2d, YAC_CDEF_ELEMENTS_REG2D, yac_cdef_elements_reg2d, INT, INTV, INTV, DOUBLEV, DOUBLEV )
#endif

/* -------------------------------------------------------------------------------- */

/** Definition of the mask

     \param mask         - mask: 0 for invalid, 1 for valid cells
     \param points_id    - id of points/cells, which the mask is associated to
     \param mask_id      - returned handle to mask struct
*/

     void yac_cdef_mask ( int const * mask,
                          int points_id,
                          int * mask_id );

#ifdef __WITHOUT_ISO_C_BINDING
    FCALLSCSUB4 ( yac_cdef_mask, YAC_CDEF_MASK, yac_cdef_mask, INTV, INT, PINT )
#endif

/* -------------------------------------------------------------------------------- */

/** Definition of the point connectivity

     \param point_id           - handle to the point struct (returned from yac_cdef_points)
     \param nbr_points         - number of points
     \param nbr_connections    - array containing number of connections for each point
     \param nbr_entries        - size of point_connectivity
     \param point_connectivity - connectivity of points
*/

     void yac_cdef_point_connectivity ( int const point_id,
                                        int const nbr_points,
                                        int const * nbr_connections,
                                        int const nbr_entries,
                                        int const * point_connectivity );

#ifdef __WITHOUT_ISO_C_BINDING
     FCALLSCSUB5 ( yac_cdef_point_connectivity, YAC_CDEF_POINT_CONNECTIVITY, yac_cdef_point_connectivity, INT, INT, INTV, INT, INTV )
#endif

/* -------------------------------------------------------------------------------- */

/** Definition of the logical process number where the inner point or cell is located

     Local points are marked with their local rank, halo point are marked with the rank
     of the original location.

     \param subdomain_id      - handle to the grid struct (returned from yac_cdef_subdomain)
     \param nbr_entries       - number of values in index_location
     \param location          -
     \param global_index      -
     \param global_index_rank -
*/
     void yac_cdef_index_location ( int const subdomain_id,
                                    int const nbr_entries,
                                    int const location,
                                    int const * global_index,
                                    int const * global_index_rank);

#ifdef __WITHOUT_ISO_C_BINDING
     FCALLSCSUB5 ( yac_cdef_index_location, YAC_CDEF_INDEX_LOCATION, yac_cdef_index_location, INT, INT, INT, INTV, INTV )
#endif



/* -------------------------------------------------------------------------------- */

/** Definition of the coupling field

     \param field_name               - character string providing the name of the coupling field
     \param component_id             - component ID
     \param domain_id                - domain ID
     \param point_ids                - point IDs 
     \param mask_ids                 - mask IDs
     \param num_pointsets            - number of pointsets per subdomain
     \param field_id                 - returned field_id which has to be used to identify coupling fields
                                       in yac_put and yac_get.
*/

       void yac_cdef_field ( char const * field_name,
                             int const component_id,
                             int const domain_id,
                             int const * point_ids,
                             int const * mask_ids,
                             int const num_pointsets,
                             int * field_id );

#ifdef __WITHOUT_ISO_C_BINDING
     FCALLSCSUB6 ( yac_cdef_field, YAC_CDEF_FIELD, yac_cdef_field, STRING, INT, INT, INTV, INTV, INT, PINT )
#endif

/* -------------------------------------------------------------------------------- */

/** Receiving of the coupling fields

     \param field_id           - 
     \param nbr_hor_points     - 
     \param nbr_vrt_bundles    - 
     \param recv_field_        - receive buffer
     \param info               - returned info argument indicating the action performed
     \param ierror             - returned error
*/
     void yac_cget_ ( int const field_id,
                      int const nbr_hor_points,
                      int const nbr_vrt_bundles,
                      double *recv_field_,
                      int    *info,
                      int    *ierror );

#ifdef __WITHOUT_ISO_C_BINDING
FCALLSCSUB6 ( yac_cget_, YAC_CGET_, yac_cget_, INT, INT, INT, DOUBLEV, PINT, PINT )
#endif

     void yac_cget ( int const field_id,
                     int const nbr_hor_points,
                     int const nbr_vrt_bundles,
                     double **recv_field,
                     int    *info,
                     int    *ierror );

/* -------------------------------------------------------------------------------- */

/** Sending of the coupling fields

     \param field_id           - 
     \param nbr_hor_points     - 
     \param nbr_vrt_bundles    - 
     \param send_field_        - send buffer
     \param info               - returned info
     \param ierror             - returned error
*/

     void yac_cput_ ( int const field_id,
                      int const nbr_hor_points,
                      int const nbr_vrt_bundles,
                      double *send_field_,
                      int    *info,
                      int    *ierror );

#ifdef __WITHOUT_ISO_C_BINDING
FCALLSCSUB5 ( yac_cput_, YAC_CPUT_, yac_cput_, INT, INT, INT, DOUBLEV, PINT, PINT )
#endif

     void yac_cput ( int const field_id,
                     int const nbr_hor_points,
                     int const nbr_vrt_bundles,
                     double *** const send_field,
                     int *info,
                     int *ierror );

/* -------------------------------------------------------------------------------- */

/** End of the definition phase, invocation of the search

     \param nbr_comps          - number of components defined on the calling process
     \param comp_ids           - list of component IDs as they are returned by yac_cdef_comp 
     \param nbr_fields         - number of fields defined on the calling process
     \param field_ids          - list of field IDs as they are returned by yac_cdef_field 
     \param ierror             - returned error
*/

void yac_csearch ( int nbr_comps,
                   int * comp_ids,
                   int nbr_fields,
                   int * field_ids,
                   int * ierror );

#ifdef __WITHOUT_ISO_C_BINDING
FCALLSCSUB5 ( yac_csearch, YAC_CSEARCH, yac_csearch, INT, INTV, INT, INTV, PINT )
#endif

/* --------------------------------------------------------------------------------
           query routines
   -------------------------------------------------------------------------------- */

/** query routine for number of coupling fields defined

     \param nbr_fields         - number of fields defined on the calling process

*/

void yac_cget_nbr_fields ( int *nbr_fields );

#ifdef __WITHOUT_ISO_C_BINDING
FCALLSCSUB1 ( yac_cget_nbr_fields, YAC_CGET_NBR_FIELDS, yac_cget_nbr_fields, PINT )
#endif

/* -------------------------------------------------------------------------------- */

/** query routine to get the list of field IDs for defined fields

     \param nbr_fields         - number of fields defined on the calling process
     \param field_ids          - list of delivered field IDs

*/

void yac_cget_field_ids ( int nbr_fields, int *field_ids );

#ifdef __WITHOUT_ISO_C_BINDING
FCALLSCSUB2 ( yac_cget_field_ids, YAC_CGET_FIELD_IDS, yac_cget_field_ids, INT, PINT )
#endif

/* ---------------------------------------------------------------------- */

/** query routine to get the field name for a given ID

     \param field_name         - field name that has been given to yac_cdef_field
     \param field_id           - ID as it has been provided by yac_cdef_field

*/

void yac_cget_field_id_from_name ( const char *field_name, int *field_id );

#ifdef __WITHOUT_ISO_C_BINDING
FCALLSCSUB2 ( yac_cget_field_name_by_id, YAC_CGET_FIELD_NAME_BY_ID, yac_cget_field_name_by_id, STRING, PINT )
#endif

/* ---------------------------------------------------------------------- */

/** query routine to get the field name for a given ID

     \param field_id           - ID as provided by yac_cdef_field
     \param field_name         - field name that has been given to yac_cdef_field

*/

void yac_cget_field_name_from_id ( int field_id, char *field_name );

#ifdef __WITHOUT_ISO_C_BINDING
FCALLSCSUB2 ( yac_cget_field_name_by_id, YAC_CGET_FIELD_NAME_BY_ID, yac_cget_field_name_by_id, INT, STRING )
#endif

/* ---------------------------------------------------------------------- */

/** query routine to get the requested send/recv operation for a given field ID

     \param field_name         - field name as provided by yac_cdef_field
     \param role               - NOTHING (0) || 1 SOURCE (1) || TARGET (2)

*/

void yac_cget_role_of_field_by_name ( char * field_name, int *role );

#ifdef __WITHOUT_ISO_C_BINDING
FCALLSCSUB2 ( yac_cget_role_of_field_by_name, YAC_CGET_ROLE_OF_FIELD_BY_NAME, yac_cget_role_of_field_by_name, STRING, PINT )
#endif

/* ---------------------------------------------------------------------- */

/** query routine to get the requested send/recv operation for a given field ID

     \param field_id           - ID as provided by yac_cdef_field
     \param role               - NOTHING (0) || 1 SOURCE (1) || TARGET (2)

*/

void yac_cget_role_of_field_by_id ( int field_id, int *role );

#ifdef __WITHOUT_ISO_C_BINDING
FCALLSCSUB2 ( yac_cget_role_of_field_by_id, YAC_CGET_ROLE_OF_FIELD_BY_ID, yac_cget_role_of_field_by_id, INT, PINT )
#endif

/* ---------------------------------------------------------------------- */

/** query routine to get coupling interval for a given field name

     \param field_name         - field name as set in yac_cdef_field
     \param timestep_string    - coupling time step as iso8601 string

*/

void yac_cget_coupling_timestep_name ( const char * field_name,
		                               char *timestep_string );

#ifdef __WITHOUT_ISO_C_BINDING
FCALLSCSUB2 ( yac_cget_coupling_timestep_name, YAC_CGET_COUPLING_TIMESTEP_NAME, yac_cget_coupling_timestep_name, STRING, STRING )
#endif

/* ---------------------------------------------------------------------- */

/** query routine to get coupling interval for a given field id

     \param field_id           - field ID (as representative for a field name)
     \param timestep_string    - coupling time step as iso8601 string

*/

void yac_cget_coupling_timestep_id ( const int field_id,
		                             char *timestep_string );

#ifdef __WITHOUT_ISO_C_BINDING
FCALLSCSUB2 ( yac_cget_coupling_timestep_id, YAC_CGET_COUPLING_TIMESTEP_ID, yac_cget_coupling_timestep_id, INT, STRING )
#endif

/* -------------------------------------------------------------------------------- */

/** query routine to get model time step for a given field name

     \param field_name         - field name as set in yac_cdef_field
     \param timestep_string    - model time step as iso8601 string

*/

void yac_cget_model_timestep_name ( const char * field_name,
	  		                        char *timestep_string );

#ifdef __WITHOUT_ISO_C_BINDING
FCALLSCSUB2 ( yac_cget_model_timestep_name, YAC_CGET_MODEL_TIMESTEP_NAME, yac_cget_model_timestep_name, STRING, STRING )
#endif

/* -------------------------------------------------------------------------------- */

/** query routine to get model time step for a given field id

     \param field_id           - field ID (as representative for a field name)
     \param timestep_string    - model time step as iso8601 string

*/

void yac_cget_model_timestep_id ( int field_id,
  		                          char *timestep_string );

#ifdef __WITHOUT_ISO_C_BINDING
FCALLSCSUB2 ( yac_cget_model_timestep_id, YAC_CGET_MODEL_TIMESTEP_ID, yac_cget_model_timestep_id, INT, STRING )
#endif

/* --------------------------------------------------------------------------------
           auxiliary routines
   -------------------------------------------------------------------------------- */

/** auxiliary routine

 * @param  filestem   basename of stdout/stderr files
 * @param  lenstr     significant length (without \0) of "filestem"
 * @param  parallel   flag for direction of output
                             parallel = 1 : Create single output files for each process
                             otherwise    : Create output files only for process 0.
                                           The output of other processes is not redirected.
 * @param  my_pe      local rank
 * @param  npes       total number of processes in set
 * @param  ierror     return code
                             = 0 : no error
                             = 1 : error in malloc
*/

void yac_redirstdout ( char *filestem, int lenstr,
                       int parallel, int my_pe,
                       int npes, int *ierror );

#ifdef __WITHOUT_ISO_C_BINDING
FCALLSCSUB6 ( yac_redirstdout, YAC_REDIRSTDOUT, yac_redirstdout, STRING, INT, INT, INT, INT, PINT )
#endif
