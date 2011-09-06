#include "utils.h"
#include "grid.h"
#include "component.h"
#include "geometry.h"

void bisection_search (double const * data, unsigned data_length,
                       double const * axis_data, unsigned axis_length,
                       int * position, int * found, double period);

void bisection_search_int (int const * data, unsigned data_length,
                           int const * axis_data, unsigned axis_length,
                           int * position, int * found);

void location (int const * data, unsigned data_length,
               int const * axis_data, unsigned axis_length,
               int * position, int * found);

unsigned search_init (struct grid * grid_data);

void do_cell_search (struct grid const grid_data, unsigned const search_id, 
                     struct dep_list * tgt_to_src_cells);
                           // determines for every target cell all overlapping source
                           // cells
                           // returns a dependency list that contains the
                           // respective cell indices (usefull for conservative remapping)
void do_point_search_c (struct grid const grid_data, unsigned const search_id, 
                        struct dep_list * tgt_to_src_cells);
                           // searches for every target corner the source cell into
                           // which the point falls
                           // returns a dependency list that contains for every target
                           // corner the respective source cell index
void do_point_search_p (struct grid const grid_data, unsigned const search_id, 
                        struct dep_list * target_to_src_points);
                           // searches for every target corner the source cell into
                           // which the point falls
                           // returns a dependency list that contains for every target
                           // corner the indices of the corners of the respective source
                           // cell

void free_search(unsigned search_id);

