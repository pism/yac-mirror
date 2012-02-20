#include "tests.h"
#include "read_icon.h"
#include "grid.h"

int main(void) {

   struct grid icon_grid;

   read_icon_grid(&icon_grid, "iconR2B00-grid.nc");

   if (get_num_grid_cells(icon_grid) != 80)
      PUT_ERR("wrong number of grid cells");
}