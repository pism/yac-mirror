#include "tests.h"
#include "component.h"
#include "utils.h"

#include <stdlib.h>
#include <stdio.h>

#include "create_task_list.h"

int main () {

  int nbr_transient_couples = 2;
  int nbr_components        = 1;
  int component_ids[1];
  struct component * component;

  int i;
  int action;

  component = malloc ( 1 * sizeof (*component) );
  init_component ( component, "test");
  component_ids[0] = pointer_to_unique_id(component);

  nbr_transient_couples = 2;

  /* Mimick XML configuration */

  transient_couple = malloc ( nbr_transient_couples * sizeof(transient_couple[0]) );

  /* Mimick XML input to describe transfer tasks */

  for ( i = 0 ; i < nbr_transient_couples; i++ ) {
    transient_couple[i].role             = SENDER;
    transient_couple[i].source_comp_id   = i % 2;
    transient_couple[i].source_domain_id = i;
    transient_couple[i].target_comp_id   = i;
    transient_couple[i].target_domain_id = 1;
    transient_couple[i].interpolation    = i % 2;
  }

  action = create_task_list ( nbr_transient_couples, nbr_components, component_ids );

  if ( action == 0 ) {
    printf ( "No component as either source or target.\n");
    return TEST_EXIT_CODE;;
  }

  /* Free test for playing around */

  nbr_transient_couples = 100;

  transient_couple = realloc ( transient_couple, nbr_transient_couples * sizeof(transient_couple[0]) );

  /* Mimick XML input to describe transfer tasks */

  for ( i = 0 ; i < nbr_transient_couples; i++ ) {
    transient_couple[i].role             = SENDER;
    transient_couple[i].source_comp_id   = i % 5;
    transient_couple[i].source_domain_id = i % 2;
    transient_couple[i].target_comp_id   = i % 4;
    transient_couple[i].target_domain_id = 1;
    transient_couple[i].interpolation    = i % 50;
  }

  action = create_task_list ( nbr_transient_couples, nbr_components, component_ids );

  return TEST_EXIT_CODE;
}

