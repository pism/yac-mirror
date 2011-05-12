/* -----------------------------------------------------------------------------

   C and Fortran description of the user API

   ----------------------------------------------------------------------------- */

#include "cfortran.h"


/*      Elementary definition of the grid
        ---------------------------------

     comp_id     - component Id
     ndim        - number of dimensions
     grid_shape  - dimension(s) of the grid
     grid_id     - returned handle to the grid struct
*/

     void cdef_grid ( int const comp_id,
		      int const ndim,
		      int * grid_shape,
		      int * grid_id );

FCALLSCSUB4 ( cdef_grid, CDEF_GRID, cdef_grid, INT, INT, INTV, PINT )

/* --------------------------------------------------------------------------------

        Definition of a set of points
        -----------------------------

     grid_id      - handle to the grid struct (returned from cdef_grid)
     nbr_points   - number of points
     nbr_cells    - number of cells
     x_points     - array of point longitudes
     y_points     - array of point latitudes
     point_id     - returned handle to the points struct
*/

     void cdef_points  ( int const grid_id,
			 int const nbr_points,
			 int const nbr_cells,
			 double const *x_points,
			 double const *y_points,
			 int *point_id );

FCALLSCSUB6 ( cdef_points, CDEF_POINTS, cdef_points, INT, INT, INT, DOUBLEV, DOUBLEV, PINT )

/* --------------------------------------------------------------------------------

        Definition of a set of elements
        -------------------------------

     grid_id               - handle to the grid struct (returned from cdef_grid)
     nbr_points            - number of points
     nbr_cells             - number of cells
     num_vertices_per_cell - array containing the number of vertices for each cell
     x_vertices            - array of vertex longitudes
     y_vertices            - array of vertex latitudes
     vertex_to_cell        - connectivity of vertices belonging to cells
*/
     void cdef_elements ( int const grid_id,
			  int const nbr_vertices,
			  int const nbr_cells,
                          int *num_vertices_per_cell,
			  double *x_vertices,
			  double *y_vertices,
			  int *cell_to_vertex_dep );

FCALLSCSUB7 ( cdef_elements, CDEF_ELEMENTS, cdef_elements, INT, INT, INT, INTV, DOUBLEV, DOUBLEV, INTVV )

/* --------------------------------------------------------------------------------

        Definition of the cell mask
        ---------------------------

     grid_id        - handle to the grid struct (returned from cdef_grid)
     nbr_cells      - number of cells
     cell_mask      - mask: 0 for unvalid, 1 for valid cells
     mask_id        - returned handle to mask struct
*/

void cdef_cell_mask ( int const grid_id,
                      int const nbr_cells,
                      int * const cell_mask,
                      int * mask_id );

FCALLSCSUB4 ( cdef_cell_mask, CDEF_CELL_MASK, cdef_cell_mask, INT, INT, INTV, PINT )

/* --------------------------------------------------------------------------------

        Definition of the point mask
        ----------------------------

     point_id       - handle to the point struct (returned from cdef_points)
     nbr_points     - number of points
     point_mask     - mask: 0 for unvalid, 1 for valid cells
     mask_id        - returned handle to mask struct
*/

void cdef_point_mask ( int const point_id,
                       int const nbr_points,
                       int * const point_mask,
                       int * mask_id );

FCALLSCSUB4 ( cdef_point_mask, CDEF_POINT_MASK, cdef_point_mask, INT, INT, INTV, PINT )

/* --------------------------------------------------------------------------------

        Definition of the point connectivity
        ------------------------------------

     point_id           - handle to the point struct (returned from cdef_points)
     nbr_points         - number of points
     nbr_connections    - array containing number of connections for each point
     nbr_entries        - size of point_connectivity 
     point_connectivity - connectivity of points
*/

void cdef_point_connectivity ( int const point_id,
                               int const  nbr_points,
                               int * const nbr_connections,
                               int const nbr_entries,
                               int * const point_connectivity );

FCALLSCSUB5 ( cdef_point_connectivity, CDEF_POINT_CONNECTIVITY, cdef_point_connectivity, INT, INT, INTV, INT, INTV )
