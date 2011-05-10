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

     void def_grid ( int const comp_id,
		     int const ndim,
		     int * grid_shape,
		     int * grid_id );

FCALLSCSUB4 ( def_grid, DEF_GRID, def_grid, INT, INT, INTV, PINT )

/* --------------------------------------------------------------------------------

        Definition of a set of points
        -----------------------------

     grid_id      - handle to the grid struct (returned from def_grid)
     nbr_points   - number of points
     nbr_cells    - number of cells
     x_points     - array of point longitudes
     y_points     - array of point latitudes
     point_id     - returned handle to the points struct
*/

     void def_points  ( int const grid_id,
			int const nbr_points,
			int const nbr_cells,
			double const *x_points,
			double const *y_points,
			int *point_id );

FCALLSCSUB6 (def_points, DEF_POINTS, def_points, INT, INT, INT, DOUBLEV, DOUBLEV, PINT )

/* --------------------------------------------------------------------------------

        Definition of a set of elements
        -------------------------------

     grid_id        - handle to the grid struct (returned from def_grid)
     nbr_points     - number of points
     nbr_cells      - number of cells
     x_vertices     - array of vertex longitudes
     y_vertices     - array of vertex latitudes
     vertex_to_cell - connectivity of vertices belonging to cells
*/
     void def_elements ( int const grid_id,
			 int const nbr_vertices,
			 int const nbr_cells,
			 double const *x_vertices,
			 double const *y_vertices,
			 double const *vertex_to_cell );

FCALLSCSUB6 (def_elements, DEF_ELEMENTS, def_elements, INT, INT, INT, DOUBLEV, DOUBLEV, INTVV )

/* --------------------------------------------------------------------------------

        Definition of the cell mask
        ---------------------------

     grid_id        - handle to the grid struct (returned from def_grid)
     nbr_cells      - number of cells
     cell_mask      - mask: 0 for unvalid, 1 for valid cells
     mask_id        - returned handle to mask struct
*/

void def_cell_mask ( int const grid_id,
                     int const nbr_cells,
                     int * const cell_mask,
                     int * mask_id );

FCALLSCSUB4 ( def_cell_mask, DEF_CELL_MASK, def_cell_mask, INT, INT, INTV, PINT )

/* --------------------------------------------------------------------------------

        Definition of the point mask
        ----------------------------

     point_id       - handle to the point struct (returned from def_points)
     nbr_points     - number of points
     point_mask     - mask: 0 for unvalid, 1 for valid cells
     mask_id        - returned handle to mask struct
*/

void def_point_mask ( int const point_id,
                      int const nbr_points,
                      int * const point_mask,
                      int * mask_id );

FCALLSCSUB4 ( def_point_mask, DEF_POINT_MASK, def_point_mask, INT, INT, INTV, PINT )

/* --------------------------------------------------------------------------------

        Definition of the point connectivity
        ------------------------------------

     point_id           - handle to the point struct (returned from def_points)
     nbr_points         - number of points
     nbr_connections    - array containing number of connections for each point
     nbr_entries        - size of point_connectivity 
     point_connectivity - connectivity of points
*/

void def_point_connectivity ( int const point_id,
                              int const  nbr_points,
                              int * const nbr_connections,
                              int const nbr_entries,
                              int * const point_connectivity );

FCALLSCSUB5 ( def_point_connectivity, DEF_POINT_CONNECTIVITY, def_point_connectivity, INT, INT, INTV, INT, INTV )
