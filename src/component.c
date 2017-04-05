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
 * URL: https://doc.redmine.dkrz.de/YAC/html/index.html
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
#include "utils.h"
#include "component.h"
#include "yacpar.h"
#include "xml/config_xml.h"
#include "communicator_local.h"

// general component struct
struct component {

  // general component data

  char * name;
  unsigned int global_comp_id;
  struct communicator * communicator;
  unsigned io_proc_step;
};

static unsigned compute_io_proc_step(unsigned comm_size) {

  unsigned num_procs_per_node;

  // estimate the number of processes per node
  if (comm_size % 36 == 0) {
    num_procs_per_node = 36;
  } else if (comm_size % 24 == 0) {
    num_procs_per_node = 24;
  } else if (comm_size % 16 == 0) {
    num_procs_per_node = 16;
  } else if (comm_size % 12 == 0) {
    num_procs_per_node = 12;
  } else if (comm_size % 8 == 0) {
    num_procs_per_node = 8;
  } else if (comm_size % 6 == 0) {
    num_procs_per_node = 6;
  } else if (comm_size % 4 == 0) {
    num_procs_per_node = 4;
  } else if (comm_size % 2 == 0) {
    num_procs_per_node = 2;
  } else {
    num_procs_per_node = 1;
  }

  unsigned num_nodes = comm_size / num_procs_per_node;
  unsigned num_io_procs = MIN((unsigned)sqrt((float)num_nodes), 64);
  return ((num_nodes + num_io_procs - 1) / num_io_procs) * num_procs_per_node;
}

struct component * yac_component_new(char const * name) {

   struct component * comp;

   comp = malloc(1 * sizeof(*comp));

   comp->name = malloc ((strlen(name) + 1) * sizeof(comp->name[0]));

   // store user and derived data

   strcpy(comp->name, name);

#ifdef USE_XML2
   comp->global_comp_id = yac_xml_get_component_id_by_component_name (name);

   if ( (int) comp->global_comp_id == -1 ) {
     fprintf (stderr, "Check def_comp call and xml file for %s!\n", name);
     yac_internal_abort_message ( "ERROR: mismatch in component name", __FILE__, __LINE__ );
   }

#else
   comp->global_comp_id = yac_hash(name);
#endif

#ifdef DEBUG
   printf ("global component id is %u \n", comp->global_comp_id);
#endif

   if (yac_is_local_comm(yac_world_comm))
      comp->communicator = yac_named_local_comm_new(yac_world_comm, name);
   else
      comp->communicator = yac_comm_split (yac_world_comm, comp->global_comp_id, 0);

   comp->io_proc_step =
      compute_io_proc_step(yac_get_comm_size(comp->communicator));

   return comp;
}

const char * yac_component_get_name(struct component * comp) {

   if (comp == NULL)
      yac_internal_abort_message("ERROR: invalid component pointer",
                                 __FILE__, __LINE__ );

  return comp->name;
}

unsigned int yac_component_get_global_id(struct component * comp) {

   if (comp == NULL)
      yac_internal_abort_message("ERROR: invalid component pointer",
                                 __FILE__, __LINE__ );

   return comp->global_comp_id;
}

struct communicator * yac_component_get_communicator(struct component * comp) {

   if (comp == NULL)
      yac_internal_abort_message("ERROR: invalid component pointer",
                                 __FILE__, __LINE__ );

   return comp->communicator;
}

void yac_component_set_io_proc_step(struct component * comp,
                                    unsigned io_proc_step) {

   if (comp == NULL)
      yac_internal_abort_message("ERROR: invalid component pointer",
                                 __FILE__, __LINE__ );

   if (io_proc_step == 0)
      yac_internal_abort_message("ERROR: invalid io_proc_step",
                                 __FILE__, __LINE__ );

   comp->io_proc_step = io_proc_step;
}

unsigned yac_component_get_io_proc_step(struct component * comp) {

   if (comp == NULL)
      yac_internal_abort_message("ERROR: invalid component pointer",
                                 __FILE__, __LINE__ );

   return comp->io_proc_step;
}

void yac_component_delete(struct component * comp) {

   if (comp == NULL)
      yac_internal_abort_message("ERROR: invalid component pointer",
                                 __FILE__, __LINE__ );

  free(comp->name);
  yac_free_communicator(comp->communicator);
  free(comp);
}
