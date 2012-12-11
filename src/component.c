/**
 * @file component.c
 *
 * @copyright Copyright  (C)  2013 Moritz Hanke <hanke@dkrz.de>
 *                                 Rene Redler <rene.redler@mpimet.mpg.de>
 *
 * @version 1.0
 * @author Moritz Hanke <hanke@dkrz.de>
 *         Rene Redler <rene.redler@mpimet.mpg.de>
 */
/*
 * Keywords:
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler <rene.redler@mpimet.mpg.de>
 * URL: https://redmine.dkrz.de/doc/YAC/html/index.html
 *
 * This file is part of YAC.
 *
 * YAC is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * YAC is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with YAC.  If not, see <http://www.gnu.org/licenses/gpl.txt>.
 */

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "component.h"
#include "create_task_list.h"
#include "yacpar.h"
#include "xml/config_xml.h"
#include "communicator_local.h"
#ifndef USE_XML2
#include "utils.h"
#endif
void init_component (struct component * component, char const * name) {

   unsigned name_length;

   name_length = strlen(name);

   component->name = malloc ((name_length + 1) * sizeof(component->name[0]));

   // store user and derived data

   strcpy(component->name,name);

   component->numOfGrids     = 0;
   component->grids          = NULL;
#ifdef USE_XML2
   component->global_comp_id = get_component_id_by_component_name (name);
#else
   component->global_comp_id = hash(name);
#endif

#ifdef DEBUG
   printf ("global component id is %u \n", component->global_comp_id);
#endif
   switch (world_comm.type) {

      case LOCAL: {

         init_named_local_comm (&world_comm, &component->communicator, name);
         break;
      }
      case MPI: {

         comm_split (world_comm, component->global_comp_id, 0, &component->communicator);
         break;
      }
   };
}

void add_grid_to_component (struct component * component, struct grid * grid) {

   ++component->numOfGrids;
   component->grids = realloc(component->grids, component->numOfGrids * 
                              sizeof (component->grids[0]));
   component->grids[component->numOfGrids-1] = grid;
}

