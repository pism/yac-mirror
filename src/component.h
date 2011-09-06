#ifdef __with_MPI
#include "yacpar.h"
#endif
#include "grid.h"
#include "utils.h"

// general component struct
struct component {

  // general component data

  char * name;
  int numOfGrids;
  unsigned int global_comp_id;
  struct grid ** grids;
#ifdef __with_MPI
  MPI_Comm communicator;
  MPI_Comm active_communicator;
#else
  int communicator;
  int active_communicator;
#endif

};

void init_component (struct component * component, char const * name);
void add_grid_to_component (struct component * component, struct grid * grid);
