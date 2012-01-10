#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "component.h"
#include "utils.h"

void init_component (struct component * component, char const * name) {

   unsigned name_length;
   unsigned int id;

   name_length = strlen(name);

   component->name = malloc ((name_length + 1) * sizeof(component->name[0]));

   // store user and derived data

   strcpy(component->name,name);
   id = hash(name);

   component->numOfGrids     = 0;
   component->grids          = NULL;
   component->global_comp_id = (int) id;

#ifdef DEBUG
   printf ("global component id is %u \n", component->global_comp_id);
#endif

#ifdef __with_MPI
   // component->communicator = split (component->global_comp_id);
#else
   component->communicator = 0;
#endif

}

void add_grid_to_component (struct component * component, struct grid * grid) {

   ++component->numOfGrids;
   component->grids = realloc(component->grids, component->numOfGrids * 
                              sizeof (component->grids[0]));
   component->grids[component->numOfGrids-1] = grid;
}

