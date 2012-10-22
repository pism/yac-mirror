//#define VERBOSE

#include <stdlib.h>
#include <stdio.h>
#include "config_xml.h"
#include "tests.h"
#include "utils.h"
#include "component.h"
#include "fields.h"
#include "interface.h"
#include "create_task_list.h"

void yac_cdef_comp_dummy ( char const * comp_name, int * comp_ids );

/* ------------------------------------------------- */

int main () {

  int i, n;
  int ierror = 0;

  int nbr_comps;
  int nbr_active_comps;
  int nbr_fields = 1;

  int * global_comp_ids;
  int * comp_ids;
  int * field_ids;
  int * domain_ids;
  int * subdomain_ids;

  /* For simplicity we define the same 5 fields that are in the xml file */

  typedef char * string;
  string fieldName[5];
 
  fieldName[0] = "sea_surface_temperature";
  fieldName[1] = "wind_speed";
  fieldName[2] = "water_flux_into_sea_water";
  fieldName[3] = "grid_eastward_wind";
  fieldName[4] = "grid_northward_wind";

  struct component * component;
  struct coupling_field * cpl_field;

  /* The initialisation phase includes the reading of the XML file */
#ifdef VERBOSE
  printf (". main: calling yac_cinit\n");
#endif
  yac_cinit ();

  /* The usual component definition, here for two sequential components on the same process */

  nbr_active_comps = 0;
  nbr_comps = get_number_of_components();

  comp_ids        = malloc ( nbr_comps * sizeof (*comp_ids ) );
  domain_ids      = malloc ( nbr_comps * sizeof (*domain_ids ) );
  global_comp_ids = malloc ( nbr_comps * sizeof (*global_comp_ids ) );
  subdomain_ids   = malloc (         1 * sizeof (*subdomain_ids ) );

#ifdef VERBOSE
  printf (". main: calling yac_cdef_comp\n");
#endif
  for ( i = 0; i < nbr_comps; i++ ) {
    if ( i == 0 ) {
      yac_cdef_comp ( "ICON-ocean", &comp_ids[i] );
#ifdef VERBOSE
      printf ( ". main: defined one component with local comp ID %i \n", comp_ids[i] );
#endif
      nbr_active_comps++;
    }
    if ( i == 1 ) {
      yac_cdef_comp ( "ICON-atmosphere", &comp_ids[i] );
#ifdef VERBOSE
      printf ( ". main: defined one component with local comp ID %i \n", comp_ids[i] );
#endif
      nbr_active_comps++;
    }
  }

  /* Grid definition for the first component (ICON-ocean) */

  int nbr_vertices = 4;
  int nbr_cells = 1;

  int *cell_to_vertex;
  int *nbr_vertices_per_cell;
  double *x_vertices, *y_vertices;

  nbr_vertices_per_cell = malloc ( nbr_cells * sizeof(*nbr_vertices_per_cell));
  cell_to_vertex        = malloc ( nbr_cells *  nbr_vertices * sizeof(*cell_to_vertex));
  x_vertices            = malloc ( nbr_vertices * sizeof(*x_vertices));
  y_vertices            = malloc ( nbr_vertices * sizeof(*y_vertices));

  for ( n = 0; n < nbr_cells; ++n ) {
    nbr_vertices_per_cell[n] = 4;
    for ( i = 0; i < nbr_vertices; ++i ) {
      cell_to_vertex[n*nbr_vertices+i] = 1;
      x_vertices[i] = 170.0;
      y_vertices[i] = -80.0;
    }
  }

  yac_cdef_subdomain ( comp_ids[0], "grid1", &subdomain_ids[0] );

  yac_cdef_elements_unstruct ( subdomain_ids[0], nbr_vertices, nbr_cells, nbr_vertices_per_cell,
		               x_vertices, y_vertices, cell_to_vertex );

  yac_cconnect_subdomains ( comp_ids[0], 1, subdomain_ids, &domain_ids[0] );

  /* Field definition for the first component (ICON-ocean) */

  int compA = 0;

  component = unique_id_to_pointer(comp_ids[compA]);
  global_comp_ids[compA] = component->global_comp_id;
 
  nbr_fields = get_number_of_transients_in_component_by_component_id(global_comp_ids[compA]);
#ifdef VERBOSE
  printf (". main: number of fields in component %i is %i\n", global_comp_ids[compA], nbr_fields);
#endif
  field_ids = malloc ( nbr_fields * sizeof(*field_ids) );

  for ( i = 0; i < nbr_fields; i++ ) {
    cpl_field = malloc ( 1 * sizeof(*cpl_field) );
    field_ids[i] = pointer_to_unique_id(cpl_field);
    cpl_field->global_field_id = get_transient_id_by_transient_standard_name ( fieldName[i] );
    cpl_field->global_comp_id  = global_comp_ids[compA];
  }

  /* Field definition for the second component (ICON-atmosphere) */

  yac_cdef_subdomain ( comp_ids[1], "grid2", &subdomain_ids[0] );

  yac_cdef_elements_unstruct ( subdomain_ids[0], nbr_vertices, nbr_cells, nbr_vertices_per_cell,
		               x_vertices, y_vertices, cell_to_vertex );

  yac_cconnect_subdomains ( comp_ids[1], 1, subdomain_ids, &domain_ids[1] );

  /* As the grid is stored inside yac we can reuse our memory here */

  free(x_vertices);
  free(y_vertices);
  free(nbr_vertices_per_cell);
  free(cell_to_vertex);

  /* Grid definition for the second component (ICON-atmosphere) */

  int compB = 1;

  component = unique_id_to_pointer(comp_ids[compB]);
  global_comp_ids[compB] = component->global_comp_id;

  int i0 = nbr_fields;

  nbr_fields += get_number_of_transients_in_component_by_component_id(global_comp_ids[compB]);
#ifdef VERBOSE
  printf (". main: number of fields in component %i is %i\n", global_comp_ids[compB], nbr_fields-i0);
#endif
  field_ids = realloc ( field_ids, nbr_fields * sizeof(*field_ids) );

  for ( i = i0; i < nbr_fields; i++ ) {
    cpl_field = malloc ( 1 * sizeof(*cpl_field) );
    field_ids[i] = pointer_to_unique_id(cpl_field);
    cpl_field->global_field_id = get_transient_id_by_transient_standard_name ( fieldName[i-i0] );
    cpl_field->global_comp_id  = global_comp_ids[compB];
  }

  /* Search. */

#ifdef VERBOSE
  printf (". main: calling yac_csearch\n");
#endif
  yac_csearch ( 2, comp_ids, nbr_fields, field_ids, &ierror );

  free(global_comp_ids);
  free(comp_ids);

  return TEST_EXIT_CODE;
}

/* ---------------------------------------------------------- */

void yac_cdef_comp_dummy ( char const * comp_name, int * comp_ids ) {

  struct component * component;

  int global_comp_id;

  /* Mimick the initialisation of components [yac_cdef_comp]

  For yac_csearch the user has to provide a (list of)
  component ID(s) which is generated by the yac_cdef_comp
  call(s).

  Here we define one component. */

  component = malloc ( 1 * sizeof (*component) );
  init_component ( component, comp_name);
  *comp_ids = pointer_to_unique_id(component);

  /* Assign global IDs received from XML layer to internal data struct. */

  global_comp_id = get_component_id_by_component_name ( comp_name );

  if ( global_comp_id < 0 ) {
#ifdef VERBOSE
    printf (".. yac_cdef_comp_dummy: no such component %s in xml file \n", comp_name);
#endif
    exit (EXIT_FAILURE);
  }

  component->global_comp_id = global_comp_id;
}
