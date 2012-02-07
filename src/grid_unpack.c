#include <stdlib.h>

#include "grid.h"
#include "grid_reg2d.h"
#include "grid_curve2d.h"
#include "grid_unstruct.h"
#include "utils.h"

/** \file grid_unpack.c
  * \brief Generic rountine to initialise packing of grids.
 **/

void unpack_grid(struct grid * grid, double * dble_buf, unsigned * dble_buf_data_size,
                 unsigned * uint_buf, unsigned * uint_buf_data_size) {

   if (uint_buf[0] == hash("REG2D"))
      init_packed_reg2d_grid(grid, dble_buf, dble_buf_data_size, uint_buf, uint_buf_data_size);
   else if (uint_buf[0] == hash("CURVE2D"))
      init_packed_curve2d_grid(grid, dble_buf, dble_buf_data_size, uint_buf, uint_buf_data_size);
   else if (uint_buf[0] == hash("UNSTRUCT"))
      init_packed_unstruct_grid(grid, dble_buf, dble_buf_data_size, uint_buf, uint_buf_data_size);
   else {
      abort_message ( "ERROR: grid must be one of REG2D|CURVE2D|UNSTRUCT.", __FILE__, __LINE__ );
   }
}
