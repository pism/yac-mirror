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
#include "yacpar.h"
#include "xml/config_xml.h"
#include "communicator_local.h"
#ifndef USE_XML2
#include "utils.h"
#endif

// general component struct
struct component {

  // general component data

  char * name;
  unsigned int global_comp_id;
  struct communicator communicator;
};

struct component * component_new(char const * name) {

   struct component * comp;

   comp = malloc(1 * sizeof(*comp));

   comp->name = malloc ((strlen(name) + 1) * sizeof(comp->name[0]));

   // store user and derived data

   strcpy(comp->name, name);

#ifdef USE_XML2
   comp->global_comp_id = yac_xml_get_component_id_by_component_name (name);
#else
   comp->global_comp_id = hash(name);
#endif

#ifdef DEBUG
   printf ("global component id is %u \n", comp->global_comp_id);
#endif
   switch (yac_world_comm.type) {

      case LOCAL: {

         init_named_local_comm (&yac_world_comm, &comp->communicator, name);
         break;
      }
      case MPI: {

         comm_split (yac_world_comm, comp->global_comp_id, 0, &comp->communicator);
         break;
      }
   };

   return comp;
}

const char * component_get_name(struct component * comp) {

  return comp->name;
}

unsigned int component_get_global_id(struct component * comp) {

   return comp->global_comp_id;
}

struct communicator * component_get_communicator(struct component * comp) {

   return &comp->communicator;
}

void component_delete(struct component * comp) {

  free(comp->name);
  free_communicator(&(comp->communicator));
  free(comp);
}
