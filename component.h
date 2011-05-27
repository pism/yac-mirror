#include "grid.h"

// general component struct
struct component {

  // general component data

  char * name;
  int numOfGrids;
  struct grid ** grids;
};

void init_component (struct component * component, char const * name);
void add_grid_to_component (struct component * component, struct grid * grid);
