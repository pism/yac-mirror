//#include <stdio.h>
#include <stdlib.h>
#include "config_xml.h"

#define FIRST  0
#define SECOND 1
#define THIRD  2

#define FIRST_ID  1
#define SECOND_ID 2
#define THIRD_ID  3

int main(void) {

   // initialization

	char* filename = "./src/coupling.xml";          // file ok
//	char* filename = "./src/couplin.xml";           // file corrupt
// char* filename = "./src/couplig.xml";           // file not found
	init_config_xml(filename);

	// components

	// TODO behavior if ID or index is invalid

	printf("\nTesting components:\n\n");

	int a = get_number_of_components();
	printf("No of components: %d\n", a);

	int c = get_component_id(FIRST_ID);
	printf("ID of component %d: %d\n", FIRST_ID, c);

	component* a_component = malloc(sizeof(component));
	get_component(FIRST, a_component);
	printf("Component w/ name %s and id %d\n", a_component->name,
	      a_component->global_id);

	component* b_component = malloc(sizeof(component));
	get_component_by_id(SECOND_ID, b_component);
	printf("Component by ID w/ name %s and id %d\n", b_component->name,
	      b_component->global_id);

	// TODO does not exist, should return NULL
	component* c_component = malloc(sizeof(component));
   get_component_by_id(5, c_component);
   if (c_component == NULL) {
      printf("Component is NULL \n");
   } else {
      printf("Component by ID w/ name %s and id %d\n", c_component->name,
            c_component->global_id);
   }

   char* a_name = get_component_name(FIRST);
   printf("Component w/ name %s \n", a_name);

   char* b_name = get_component_name_by_id(FIRST_ID);
   printf("Component w/ name %s \n", b_name);

   char* a_model = get_component_model(FIRST);
   printf("Component w/ model %s \n", a_model);

   char* b_model = get_component_model_by_id(FIRST_ID);
   printf("Component w/ model %s \n", b_model);

   char* a_simulated = get_component_simulated(FIRST);
   printf("Component w/ simulated %s \n", a_simulated);

   char* b_simulated = get_component_simulated_by_id(FIRST_ID);
   printf("Component w/ simulated %s \n", b_simulated);

   int a_no_t = get_number_of_transients(FIRST);
   printf("Component w/ %d transients \n", a_no_t);

   int b_no_t = get_number_of_transients_by_id(FIRST_ID);
   printf("Component w/ %d transients \n", b_no_t);

   int a_no_g = get_number_of_grids(FIRST);
   printf("Component w/ %d grids \n", a_no_g);

   int b_no_g = get_number_of_grids(FIRST_ID);
   printf("Component w/ %d grids \n", b_no_g);

   transient* a_transients = malloc(a_no_t * sizeof(transient));
   get_component_transients(FIRST, a_transients);
   int i;
   for (i = 0; i < a_no_t; i++) {
      printf("Transient w/ name %s and ID %d \n", a_transients[i].name,
            a_transients[i].global_id);
   }

   transient* b_transients = malloc(b_no_t * sizeof(transient));
   get_component_transients_by_id(FIRST_ID, b_transients);
   for (i = 0; i < b_no_t; i++) {
      printf("Transient w/ name %s and ID %d \n", b_transients[i].name,
                  b_transients[i].global_id);
   }

   grid* a_grids = malloc(a_no_g * sizeof(grid));
   get_component_grids(FIRST, a_grids);
   for (i = 0; i < a_no_g; i++) {
      printf("Grid w/ name %s and ID %d \n", a_grids[i].name,
            a_grids[i].global_id);
   }

   grid* b_grids = malloc(b_no_g * sizeof(grid));
   get_component_grids_by_id(FIRST_ID, b_grids);
   for (i = 0; i < b_no_g; i++) {
      printf("Grid w/ name %s and ID %d \n", b_grids[i].name,
            b_grids[i].global_id);
   }

   // couples

   printf("\nTesting couples:\n\n");

   int b = get_number_of_couples();
   printf("No of couples: %d\n", b);

   int first_component_id = get_first_component_id(FIRST);
   printf("First component ID: %d \n", first_component_id);

   int second_component_id = get_second_component_id(FIRST);
   printf("Second component ID: %d \n", second_component_id);

   int min_per = get_minimal_period(FIRST);
   printf("Minimal period: %d \n", min_per);

   char* unit = get_minimal_period_unit(FIRST);
   printf("Minimal period unit: %s \n", unit);

   int no_t_c = get_number_of_transient_couples(FIRST);
   printf("Number of transient couples: %d \n", no_t_c);

   int k = get_transient_couple_source_component_id(FIRST, SECOND);
   printf("Source component ID of this transient couple: %d \n", k);

   int l = get_transient_couple_target_component_id(FIRST, SECOND);
   printf("Target component ID of this transient couple: %d \n", l);

   int t1 = get_transient_couple_source_transient_id(FIRST, SECOND);
   printf("Source transient ID of this transient couple: %d \n", t1);

   int t2 = get_transient_couple_target_transient_id(FIRST, SECOND);
   printf("Target transient ID of this transient couple: %d \n", t2);

   int g1 = get_transient_couple_source_grid_id(FIRST, SECOND);
   printf("Source grid ID of this transient couple: %d \n", g1);

   int g2 = get_transient_couple_target_grid_id(FIRST, SECOND);
   printf("Target grid ID of this transient couple: %d \n", g2);

   int multiple = get_period_multiple(FIRST, SECOND);
   printf("Period multiple of this transient couple: %d \n", multiple);

   int id = get_interpolation_done_by_component_id(FIRST, SECOND);
   printf("Interpolation done by component: %d \n", id);

   int no_interpolations = get_number_of_interpolations(FIRST, SECOND);
   printf("No. of interpolations: %d \n", no_interpolations);

   for (i = 0; i < no_interpolations; i++) {
      char* interpolation = get_interpolation(FIRST, SECOND, i);
      printf("Interpolation: %s \n", interpolation);
   }

   printf("\n");

	destroy_config_xml();
	return EXIT_SUCCESS;
}
