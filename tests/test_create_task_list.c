/**
 * @file test_create_task.c
 *
 * @copyright Copyright  (C)  2013 DKRZ, MPI-M
 *
 * @version 1.0
 *
 * @author Moritz Hanke <hanke@dkrz.de>
 *         Rene Redler  <rene.redler@mpimet.mpg.de>
 *
 */
/*
 * Keywords:
 *
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler  <rene.redler@mpimet.mpg.de>
 *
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
 *
 */

#include "tests.h"
#include "component.h"
#include "utils.h"
#include "config_xml.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "create_task_list.h"
#ifdef USE_MPI
#include "communicator_mpi.h"
#endif

void init_component_dummy (struct component * component, char const * name);

int main () {

  int nbr_components = 1;
  int component_ids[1];

  int nbr_transient_couples;

  struct component * component;
  struct transient_couple * transient_couple; 

  int i;
  int action;

  component = malloc ( 1 * sizeof (*component) );
  init_component_dummy ( component, "ICON-ocean" );
  component_ids[0] = pointer_to_unique_id(component);

  nbr_transient_couples = 2;

  /* Mimick XML configuration */

  transient_couple = malloc ( nbr_transient_couples * sizeof(*transient_couple) );

  /* Mimick XML input to describe transfer tasks */

  for ( i = 0 ; i < nbr_transient_couples; i++ ) {
    transient_couple[i].role              = SENDER;
    transient_couple[i].source_comp_id    = i % 2;
    transient_couple[i].source_domain_id  = i;
    transient_couple[i].target_comp_id    = i;
    transient_couple[i].target_domain_id  = 1;
    transient_couple[i].no_interpolations = 1;
    transient_couple[i].interpolation = malloc ( transient_couple[i].no_interpolations * sizeof ( transient_couple[i].interpolation ) );
    transient_couple[i].interpolation[0]  = i % 2;
  }

  action = create_task_list ( nbr_transient_couples, transient_couple, nbr_components, component_ids );

  if ( action == 0 ) {
    printf ( "No component as either source or target.\n");
    return TEST_EXIT_CODE;
  }

  /* Free all memory to allow creating a brand new test */

  delete_task_list();

  for ( i = 0 ; i < nbr_transient_couples; i++ ) {
    free(transient_couple[i].interpolation);
  }
  free(transient_couple);

  /* test for playing around. As create_task_list is
     now accessing xml info for interpolation comparison
     nbr_transient_couples must not be larger than the
     number of transients specified in the xml file.  */

  nbr_transient_couples = 2;

  transient_couple = malloc ( nbr_transient_couples * sizeof(*transient_couple) );

  /* Mimick XML input to describe transfer tasks */

  for ( i = 0 ; i < nbr_transient_couples; i++ ) {
    transient_couple[i].role              = SENDER;
    transient_couple[i].source_comp_id    = i % 5;
    transient_couple[i].source_domain_id  = i % 2;
    transient_couple[i].target_comp_id    = i % 4;
    transient_couple[i].target_domain_id  = 1;
    transient_couple[i].no_interpolations = 1;
    transient_couple[i].interpolation = malloc ( transient_couple[i].no_interpolations * sizeof ( transient_couple[i].interpolation ) );
    transient_couple[i].interpolation[0]  = i % 50;
  }

  action = create_task_list ( nbr_transient_couples, transient_couple, nbr_components, component_ids );

  /* and clean up again */

  delete_task_list();

  for ( i = 0 ; i < nbr_transient_couples; i++ ) {
    free(transient_couple[i].interpolation);
  }
  free(transient_couple);

  return TEST_EXIT_CODE;
}

void init_component_dummy (struct component * component, char const * name) {

   unsigned name_length;
   unsigned int id;

   name_length = strlen(name);

   component->name = malloc ((name_length + 1) * sizeof(component->name[0]));
#ifdef USE_XML2
   init_config_xml ("coupling.xml", "coupling.xsd");
#endif
   // store user and derived data

   strcpy(component->name,name);
   id = hash(name);

   component->numOfGrids     = 0;
   component->grids          = NULL;
   component->global_comp_id = (int) id;

#ifdef DEBUG
   printf ("global component id is %u \n", component->global_comp_id);
#endif
}

