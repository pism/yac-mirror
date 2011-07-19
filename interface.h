/* -----------------------------------------------------------------------------

    C and Fortran description of the user API

   ----------------------------------------------------------------------------- */
#ifdef __WITHOUT_ISO_C_BINDING
#include "cfortran.h"
#endif


/** Elementary definition of the whole system

*/
     void cham_init ();

#ifdef __WITHOUT_ISO_C_BINDING
     FCALLSCSUB0 ( cham_cinit, CHAM_CINIT, cham_cinit, )
#endif

/* -------------------------------------------------------------------------------- */

/** Finalisation

*/
     void cham_cfinalize ();

#ifdef __WITHOUT_ISO_C_BINDING
     FCALLSCSUB0 ( cham_cfinalize, CHAM_CFINALIZE, cham_cfinalize, )
#endif

/* -------------------------------------------------------------------------------- */

/** Elementary definition of the component.

     \param comp_name   - name of the component
     \param comp_id     - component Id
*/

     void cham_cdef_comp ( const char * comp_name,
                           int * comp_id );

#ifdef __WITHOUT_ISO_C_BINDING
     FCALLSCSUB2 ( cham_cdef_comp, CHAM_CDEF_COMP, cham_cdef_comp, STRING, PINT )
#endif

/* -------------------------------------------------------------------------------- */

#ifndef __with_MPI

/** Providing the local MPI communicator

*/

      void cham_cget_localcomm ( int * local_communicator );

#ifdef __WITHOUT_ISO_C_BINDING
     FCALLSCSUB1 ( cham_cget_localcomm, CHAM_CGET_LOCALCOMM, cham_cget_localcomm, PINT )
#endif

#endif

/* -------------------------------------------------------------------------------- */

/** Elementary definition of the grid.

     \param comp_id     - component Id
     \param grid_name   - name of the grid
     \param grid_id     - returned handle to the grid struct
*/

     void cham_cdef_grid ( int const comp_id,
                           const char * grid_name,
                           int * grid_id );

#ifdef __WITHOUT_ISO_C_BINDING
     FCALLSCSUB3 ( cham_cdef_grid, CHAM_CDEF_GRID, cham_cdef_grid, INT, STRING, PINT )
#endif

/* -------------------------------------------------------------------------------- */

/** Definition of a set of points for 2D regular grids.

     \param grid_id      - handle to the grid struct (returned from cham_cdef_grid)
     \param nbr_points   - number of points
     \param location     - location of points [edge|vertex|center]
     \param x_points     - array of point longitudes
     \param y_points     - array of point latitudes
     \param point_id     - returned handle to the points struct
*/

     void cham_cdef_points_reg2d ( int const grid_id,
                                   int const *nbr_points,
                                   int const location,
                                   double const *x_points,
                                   double const *y_points,
                                   int *point_id );
#ifdef __WITHOUT_ISO_C_BINDING
     FCALLSCSUB6 ( cham_cdef_points_reg2d, CHAM_CDEF_POINTS_REG2D, cham_cdef_points_reg2d, INT, INTV, INT, DOUBLEV, DOUBLEV, PINT )
#endif

/* -------------------------------------------------------------------------------- */
/** Definition of a set of points for 2D unstructured grids.

     \param grid_id      - handle to the grid struct (returned from cham_cdef_grid)
     \param nbr_points   - number of points
     \param location     - location of points [edge|vertex|center]
     \param x_points     - array of point longitudes
     \param y_points     - array of point latitudes
     \param point_id     - returned handle to the points struct
*/

     void cham_cdef_points_unstruct ( int const grid_id,
                                      int const nbr_points,
                                      int const location,
                                      double const *x_points,
                                      double const *y_points,
                                      int *point_id );

#ifdef __WITHOUT_ISO_C_BINDING
     FCALLSCSUB6 ( cham_cdef_points_unstruct, CHAM_CDEF_POINTS_UNSTRUCT, cham_cdef_points_unstruct, INT, INT, INT, DOUBLEV, DOUBLEV, PINT )
#endif

/* -------------------------------------------------------------------------------- */

/** Definition of a set of elements for an unstructured grid.

     \param grid_id               - handle to the grid struct (returned from cham_cdef_grid)
     \param nbr_points            - number of points
     \param nbr_cells             - number of cells
     \param num_vertices_per_cell - array containing the number of vertices for each cell
     \param x_vertices            - array of vertex longitudes
     \param y_vertices            - array of vertex latitudes
     \param cell_to_vertex_dep    - connectivity of vertices belonging to cells
*/
     void cham_cdef_elements_unstruct ( int const grid_id,
                                        int const nbr_vertices,
                                        int const nbr_cells,
                                        int *num_vertices_per_cell_in,
                                        double *x_vertices,
                                        double *y_vertices,
                                        int *cell_to_vertex_dep );

#ifdef __WITHOUT_ISO_C_BINDING
     FCALLSCSUB7 ( cham_cdef_elements_unstruct, CHAM_CDEF_ELEMENTS_UNSTRUCT, cham_cdef_elements_unstruct, INT, INT, INT, INTV, DOUBLEV, DOUBLEV, INTV )
#endif

/* -------------------------------------------------------------------------------- */

/** Definition of a set of elements for a 2d regular grid.

     \param grid_id               - handle to the grid struct (returned from cham_cdef_grid)
     \param nbr_cells             - 2d array containing the number of cells in each dimension
     \param cyclic                - 2d array containing information about cyclic behavior in each dimension
     \param x_vertices            - array of vertex longitudes
     \param y_vertices            - array of vertex latitudes
*/
     void cham_cdef_elements_reg2d ( int const grid_id,
                                     int const nbr_cells[2],
                                     int const cyclic[2],
                                     double *x_vertices,
                                     double *y_vertices );

#ifdef __WITHOUT_ISO_C_BINDING
     FCALLSCSUB5 ( cham_cdef_elements_reg2d, CHAM_CDEF_ELEMENTS_REG2D, cham_cdef_elements_reg2d, INT, INTV, INTV, DOUBLEV, DOUBLEV )
#endif

/* -------------------------------------------------------------------------------- */

/** Definition of the cell mask

     \param grid_id        - handle to the grid struct (returned from cham_cdef_grid)
     \param nbr_cells      - number of cells
     \param cell_mask      - mask: 0 for unvalid, 1 for valid cells
     \param mask_id        - returned handle to mask struct
*/

     void cham_cdef_cell_mask ( int const grid_id,
                                int const nbr_cells,
                                int * const cell_mask,
                                int * mask_id );

#ifdef __WITHOUT_ISO_C_BINDING
    FCALLSCSUB4 ( cham_cdef_cell_mask, CHAM_CDEF_CELL_MASK, cham_cdef_cell_mask, INT, INT, INTV, PINT )
#endif

/* -------------------------------------------------------------------------------- */

/** Definition of the point mask

     \param point_id       - handle to the point struct (returned from cham_cdef_points)
     \param nbr_points     - number of points
     \param point_mask     - mask: 0 for unvalid, 1 for valid cells
     \param mask_id        - returned handle to mask struct
*/

     void cham_cdef_point_mask ( int const point_id,
                                 int const nbr_points,
                                 int * const point_mask,
                                 int * mask_id );

#ifdef __WITHOUT_ISO_C_BINDING
     FCALLSCSUB4 ( cham_cdef_point_mask, CHAM_CDEF_POINT_MASK, cham_cdef_point_mask, INT, INT, INTV, PINT )
#endif

/* -------------------------------------------------------------------------------- */

/** Definition of the point connectivity

     \param point_id           - handle to the point struct (returned from cham_cdef_points)
     \param nbr_points         - number of points
     \param nbr_connections    - array containing number of connections for each point
     \param nbr_entries        - size of point_connectivity
     \param point_connectivity - connectivity of points
*/

     void cham_cdef_point_connectivity ( int const point_id,
                                         int const  nbr_points,
                                         int * const nbr_connections,
                                         int const nbr_entries,
                                         int * const point_connectivity );

#ifdef __WITHOUT_ISO_C_BINDING
     FCALLSCSUB5 ( cham_cdef_point_connectivity, CHAM_CDEF_POINT_CONNECTIVITY, cham_cdef_point_connectivity, INT, INT, INTV, INT, INTV )
#endif


/* -------------------------------------------------------------------------------- */

/** Get the local MPI communicator for the component

     \param local_communicator - MPI communicator for component local communication

*/

	  void cham_cdef_localcomm ( local_communicator );

#ifdef __WITHOUT_ISO_C_BINDING
     FCALLSCSUB1 ( cham_cget, CHAM_CGET_LOCALCOMM, cham_cget_localcomm, INTV )
#endif
