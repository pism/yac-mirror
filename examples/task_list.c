#define VERBOSE

#include <mpi.h>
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

   int rank;
   int npes;
   int argc;

   char **argv;

   MPI_Comm comm;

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
  string gridName[2];
  string compName[2];
 
  fieldName[0] = "sea_surface_temperature\0";
  fieldName[1] = "wind_speed\0";
  fieldName[2] = "water_flux_into_sea_water\0";
  fieldName[3] = "grid_eastward_wind\0";
  fieldName[4] = "grid_northward_wind\0";

  gridName[0] = "grid1\0";
  gridName[1] = "grid2\0";

  compName[0] = "ICON-ocean\0";
  compName[1] = "ICON-atmosphere\0";

  struct component * component;
  struct coupling_field * cpl_field;

  /* The initialisation phase includes the reading of the XML file */
#ifdef VERBOSE
  printf (". main: calling yac_cinit\n");
#endif

  MPI_Init (&argc, &argv);

  MPI_Comm_rank(MPI_COMM_WORLD,&rank);
  MPI_Comm_size(MPI_COMM_WORLD,&npes);

  if ( npes != 2 ) {
    PUT_ERR("Example needs to be started using two MPI processes.\n");
    return TEST_EXIT_CODE;
  }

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

  yac_cdef_comp ( compName[rank], &comp_ids[0] );
#ifdef VERBOSE
  printf ( ". main: defined %s with local comp ID %i \n", compName[rank], comp_ids[0] );
#endif

  nbr_active_comps++;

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
      x_vertices[0] = 170.0;
      y_vertices[0] = -80.0;
      x_vertices[1] = 171.0;
      y_vertices[1] = -80.0;
      x_vertices[2] = 171.0;
      y_vertices[2] = -81.0;
      x_vertices[3] = 171.0;
      y_vertices[3] = -81.0;
    }
  }

  yac_cdef_subdomain ( comp_ids[0], gridName[rank], &subdomain_ids[0] );

  yac_cdef_elements_unstruct ( subdomain_ids[0], nbr_vertices, nbr_cells, nbr_vertices_per_cell,
		               x_vertices, y_vertices, cell_to_vertex );

  int global_cell_id[1] = {0};
  int global_index_rank[1] = {-1};

  yac_cdef_index_location ( subdomain_ids[0], 1, CELL, global_cell_id, global_index_rank );

  yac_cconnect_subdomains ( comp_ids[0], 1, subdomain_ids, &domain_ids[0] );

  /* Field definition for the first component (ICON-ocean) */

  component = unique_id_to_pointer(comp_ids[0]);
  global_comp_ids[0] = component->global_comp_id;
 
  nbr_fields = get_number_of_transients_in_component_by_component_id(global_comp_ids[0]);
#ifdef VERBOSE
  printf (". main: number of fields in component %i is %i\n", global_comp_ids[0], nbr_fields);
#endif
  field_ids = malloc ( nbr_fields * sizeof(*field_ids) );

  // for ( i = 0; i < nbr_fields; i++ ) {
  for ( i = 0; i < 2; i++ ) {
    yac_cdef_field ( fieldName[i], comp_ids[0], domain_ids[0], NULL, NULL, 1, &field_ids[i] );
    cpl_field = unique_id_to_pointer ( field_ids[i] );

    // these two lines need to go into yac_cdef_field
    cpl_field->global_field_id = get_transient_id_by_transient_standard_name ( fieldName[i] );
    cpl_field->global_comp_id  = global_comp_ids[0];
  }

  /* As the grid is stored inside yac we can reuse our memory here */

  free(x_vertices);
  free(y_vertices);
  free(nbr_vertices_per_cell);
  free(cell_to_vertex);

  /* Search. */

#ifdef VERBOSE
  printf (". main: calling yac_csearch\n");
#endif
  yac_csearch ( nbr_active_comps, comp_ids, nbr_fields, field_ids, &ierror );

  free(global_comp_ids);
  free(comp_ids);

  MPI_Finalize();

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
