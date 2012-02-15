#include "tests.h"
#include "grid_search.h"
#include "read_icon_grid.h"
#include "grid.h"
#include "sphere_part.h"

int main(void) {

   struct grid * icon_grid = read_icon_grid("iconR2B00-grid.nc");

   struct grid_search * search = sphere_part_search_new(icon_grid);

   delete_grid_search(search);

   delete_grid(icon_grid);

   return TEST_EXIT_CODE;
}
