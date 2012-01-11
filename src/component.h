#ifndef COMPONENT_H
#define COMPONENT_H

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

/** \file component.h
  * \brief Structs and interfaces to defined model components
  *
  *        For each component a struct is generated to store component-specific
  *        information like the grids defined by a particular component.
  *
 **/


#ifdef USE_MPI
#include "yacpar.h"
#endif
#include "grid.h"
#include "dep_list.h"

// general component struct
struct component {

  // general component data

  char * name;
  int numOfGrids;
  unsigned int global_comp_id;
  struct grid ** grids;
#ifdef USE_MPI
  MPI_Comm communicator;
  MPI_Comm active_communicator;
#else
  int communicator;
  int active_communicator;
#endif

};

void init_component (struct component * component, char const * name);
void add_grid_to_component (struct component * component, struct grid * grid);

#endif
