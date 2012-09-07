#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "component.h"
#include "create_task_list.h"
#include "yacpar.h"
#include "xml/config_xml.h"

void init_component (struct component * component, char const * name) {

   unsigned name_length;

   name_length = strlen(name);

   component->name = malloc ((name_length + 1) * sizeof(component->name[0]));

   // store user and derived data

   strcpy(component->name,name);

   component->numOfGrids     = 0;
   component->grids          = NULL;
   component->global_comp_id = get_component_id_by_component_name (name);

#ifdef DEBUG
   printf ("global component id is %u \n", component->global_comp_id);
#endif
   comm_split (world_comm, component->global_comp_id, 0, &component->communicator);
}

void add_grid_to_component (struct component * component, struct grid * grid) {

   ++component->numOfGrids;
   component->grids = realloc(component->grids, component->numOfGrids * 
                              sizeof (component->grids[0]));
   component->grids[component->numOfGrids-1] = grid;
}

