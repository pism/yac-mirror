#include <stdlib.h>
#include "config_xml.h"


/**
 * Executes all given interface functions.
 *
 * Examples that are commented out are there to show that the correct error is
 * thrown. To test an error, uncomment such a line.
 */


// macros for indices
#define FIRST          0
#define SECOND         1
#define THIRD          2
#define FOURTH         3

// macros for IDs
#define FIRST_ID       1
#define SECOND_ID      2
#define THIRD_ID       3
#define FOURTH_ID      4
#define THIRTEENTH_ID 13

// constants for component names
static const char FIRST_NAME[] = "ICON-ocean";
static const char EMPTY[] = "";
static const char NON_EXISTENT[] = "Non-existent";
static const char TRANSIENT_STANDARD_NAME_EXAMPLE[] = "sea_surface_temperature";



int main(void) {


   //* initialization *********************************************************/

	char* xml_filename = "./src/xml/coupling.xml";          // file ok
//	char* filename = "./src/xml/couplin.xml";           // file corrupt
// char* filename = "./src/xml/couplig.xml";           // file not found
	char* schema_filename = "./src/xml/coupling.xsd";
	init_config_xml(xml_filename, schema_filename);


	//* components *************************************************************/

	printf("\nTesting components:\n\n");

	int a = get_number_of_components();
	printf("No of components: %d\n", a);

	int b = get_component_id(FIRST);
	printf("ID of component %d: %d\n", FIRST, b);

// expected error: index out of bounds
// int c_error = get_component_id(FOURTH);

	// expected: exists == 1
	int exists = component_name_exists_in_xml(FIRST_NAME);
	if (exists) {
	   printf("Component with name '%s' exists. \n", FIRST_NAME);
	}

	// expected: exists == 0
	exists = component_name_exists_in_xml(NON_EXISTENT);
	if (!exists) {
	   printf("Component with name '%s' does not exist. \n", NON_EXISTENT);
	}

	// expected: exists == 1
	exists = component_id_exists_in_xml(FIRST_ID);
   if (exists) {
      printf("Component with ID '%d' exists. \n", FIRST_ID);
   }

   // expected: exists == 0
   exists = component_id_exists_in_xml(THIRTEENTH_ID);
   if (!exists) {
      printf("Component with ID '%d' does not exist. \n", THIRTEENTH_ID);
   }

	int c = get_component_id_by_component_name(FIRST_NAME);
	printf("ID of component '%s': %d \n", FIRST_NAME, c);

// expected error: string NULL
// int c_error1 = get_component_id_by_component_name(NULL);
// expected error: string empty
//	int c_error2 = get_component_id_by_component_name(EMPTY);
// expected error: none, but return value of component id == -1
//	int c_error3 = get_component_id_by_component_name(NON_EXISTENT);
//	printf("ID of component '%s': %d \n", NON_EXISTENT, c_error3);

	component* a_component = malloc(sizeof(component));
	get_component(FIRST, a_component);
	printf("Component w/ name %s and id %d\n", a_component->name,
	      a_component->global_id);

// expected error: index out of bounds
//	component* a_error_component = malloc(sizeof(component));
//	get_component(FOURTH, a_error_component);

	component* b_component = malloc(sizeof(component));
	get_component_by_component_id(SECOND_ID, b_component);
	printf("Component by ID w/ name %s and id %d\n", b_component->name,
	      b_component->global_id);

// expected error: no such ID
//	component* error_component = malloc(sizeof(component));
// get_component_by_id(FOURTH_ID, error_component);

	component* c_component = malloc(sizeof(component));
	get_component_by_component_name(FIRST_NAME, c_component);
	printf("Component by name w/ name %s and id %d\n", c_component->name,
	         c_component->global_id);

//	component* c_error_component = malloc(sizeof(component));
// expected error: string NULL
//	get_component_by_component_name(NULL, c_error_component);
// expected error: string empty
//	get_component_by_component_name(EMPTY, c_error_component);
// expected error: no such ID
//	get_component_by_component_name(NON_EXISTENT, c_error_component);

   char* a_name = get_component_name(FIRST);
   printf("Component w/ name %s \n", a_name);

// expected error: index out of bounds
// char* a_error_name = get_component_name(FOURTH);

   char* b_name = get_component_name_by_component_id(FIRST_ID);
   printf("Component w/ name %s \n", b_name);

// expected error: no such ID
// char* b_error_name = get_component_name_by_id(FOURTH_ID);

   char* a_model = get_component_model(FIRST);
   printf("Component w/ model %s \n", a_model);

// expected error: index out of bounds
// char* a_error_model = get_component_model(FOURTH);

   char* b_model = get_component_model_by_component_id(FIRST_ID);
   printf("Component w/ model %s \n", b_model);

// expected error: no such ID
// char* b_error_model = get_component_model_by_id(FOURTH_ID);

   char* a_simulated = get_component_simulated(FIRST);
   printf("Component w/ simulated %s \n", a_simulated);

// expected error: index out of bounds
// char* a_error_simulated = get_component_simulated(FOURTH);

   char* b_simulated = get_component_simulated_by_component_id(FIRST_ID);
   printf("Component w/ simulated %s \n", b_simulated);

// expected error: no such ID
// char* b_error_simulated = get_component_simulated_by_id(FOURTH_ID);

   int a_no_t = get_number_of_transients(FIRST);
   printf("Component w/ %d transients \n", a_no_t);

// expected error: index out of bounds
// int a_error_no_t = get_number_of_transients(FOURTH);

   int b_no_t = get_number_of_transients_by_component_id(FIRST_ID);
   printf("Component w/ %d transients \n", b_no_t);

// expected error: no such ID
// int b_error_no_t = get_number_of_transients_by_id(FOURTH_ID);

   int a_no_g = get_number_of_grids(FIRST);
   printf("Component w/ %d grids \n", a_no_g);

// expected error: index out of bounds
// int a_error_no_g = get_number_of_grids(FOURTH);

   int b_no_g = get_number_of_grids_by_component_id(FIRST_ID);
   printf("Component w/ %d grids \n", b_no_g);

// expected error: no such ID
// int b_error_no_g = get_number_of_grids_by_id(FOURTH_ID);

   int t_id = get_transient_id_by_transient_standard_name(FIRST_ID,
         TRANSIENT_STANDARD_NAME_EXAMPLE);
   printf("Transient '%s' has id %d \n", TRANSIENT_STANDARD_NAME_EXAMPLE, t_id);

   // expected id: -1 (= error)
   int error_t_id = get_transient_id_by_transient_standard_name(FIRST_ID,
         NON_EXISTENT);
   printf("Transient '%s' has id %d \n", NON_EXISTENT, error_t_id);

   transient* a_transients = malloc(a_no_t * sizeof(transient));
   get_transients(FIRST, a_transients);
   int i;
   for (i = 0; i < a_no_t; i++) {
      printf("Transient w/ name %s and ID %d \n", a_transients[i].name,
            a_transients[i].global_id);
   }

// expected error: index out of bounds
// transient* a_error_transients = malloc(a_no_t * sizeof(transient));
// get_component_transients(FOURTH, a_error_transients);

   transient* b_transients = malloc(b_no_t * sizeof(transient));
   get_transients_by_component_id(FIRST_ID, b_transients);
   for (i = 0; i < b_no_t; i++) {
      printf("Transient w/ name %s and ID %d \n", b_transients[i].name,
                  b_transients[i].global_id);
   }

// expected error: no such ID
// transient* b_error_transients = malloc(b_no_t * sizeof(transient));
// get_component_transients_by_id(FOURTH_ID, b_error_transients);

   transient* c_transient = malloc(sizeof(transient));
   get_transient_by_id(FIRST_ID, c_transient);
   printf("Transient by ID w/ name %s and ID %d \n", c_transient->name,
         c_transient->global_id);

// expected error: no such ID
// transient* c_error_transient = malloc(sizeof(transient));
// get_transient_by_id(THIRTEENTH_ID, c_error_transient);

   grid* a_grids = malloc(a_no_g * sizeof(grid));
   get_grids(FIRST, a_grids);
   for (i = 0; i < a_no_g; i++) {
      printf("Grid w/ name %s and ID %d \n", a_grids[i].name,
            a_grids[i].global_id);
   }

// expected error: index out of bounds
// grid* a_error_grids = malloc(a_no_g * sizeof(grid));
// get_component_grids(FOURTH, a_error_grids);

   grid* b_grids = malloc(b_no_g * sizeof(grid));
   get_grids_by_component_id(FIRST_ID, b_grids);
   for (i = 0; i < b_no_g; i++) {
      printf("Grid w/ name %s and ID %d \n", b_grids[i].name,
            b_grids[i].global_id);
   }

// expected error: no such ID
// grid* b_error_grids = malloc(b_no_g * sizeof(grid));
// get_component_grids_by_id(FOURTH_ID, b_error_grids);

   grid* c_grid = malloc(sizeof(grid));
   get_grid_by_id(FIRST_ID, c_grid);
   printf("Grid by ID w/ name %s and ID %d \n", c_grid->name,
         c_grid->global_id);

// expected error: no such ID
// grid* c_error_grid = malloc(sizeof(grid));
// get_grid_by_id(THIRTEENTH_ID, c_error_grid);

   // expected: exists == 1
   exists = transient_id_exists_in_xml(FIRST_ID);
   if (exists) {
      printf("Transient with ID '%d' exists. \n", FIRST_ID);
   }

   // expected: exists == 0
   exists = transient_id_exists_in_xml(THIRTEENTH_ID);
   if (!exists) {
      printf("Transient with ID '%d' does not exist. \n", THIRTEENTH_ID);
   }

   // expected: exists == 1
   exists = grid_id_exists_in_xml(FIRST_ID);
   if (exists) {
      printf("Grid with ID '%d' exists. \n", FIRST_ID);
   }

   // expected: exists == 0
   exists = grid_id_exists_in_xml(THIRTEENTH_ID);
   if (!exists) {
      printf("Grid with ID '%d' does not exist. \n", THIRTEENTH_ID);
   }


   //* couples ****************************************************************/

   printf("\nTesting couples:\n\n");

   int couples = get_number_of_couples();
   printf("No of couples: %d\n", couples);

   int first_component_id = get_first_component_id(FIRST);
   printf("First component ID: %d \n", first_component_id);

// expected error: index out of bounds
// int error_first_component_id = get_first_component_id(FOURTH);

   int second_component_id = get_second_component_id(FIRST);
   printf("Second component ID: %d \n", second_component_id);

// expected error: index out of bounds
// int error_second_component_id = get_second_component_id(FOURTH);

   int min_per = get_minimal_period(FIRST);
   printf("Minimal period: %d \n", min_per);

// expected error: index out of bounds
// int error_min_per = get_minimal_period(FOURTH);

   char* unit = get_minimal_period_unit(FIRST);
   printf("Minimal period unit: %s \n", unit);

// expected error: index out of bounds
// char* error_unit = get_minimal_period_unit(FOURTH);

   int no_t_c = get_number_of_transient_couples(FIRST);
   printf("Number of transient couples: %d \n", no_t_c);

// expected error: index out of bounds
// int error_no_t_c = get_number_of_transient_couples(FOURTH);

   int k = get_source_component_id(FIRST, SECOND);
   printf("Source component ID of this transient couple: %d \n", k);

// expected error: index out of bounds
// int error1_k = get_transient_couple_source_component_id(FOURTH, SECOND);
// int error2_k = get_transient_couple_source_component_id(FIRST, FOURTH);

   int l = get_target_component_id(FIRST, SECOND);
   printf("Target component ID of this transient couple: %d \n", l);

// expected error: index out of bounds
// int error1_l = get_transient_couple_target_component_id(FOURTH, SECOND);
// int error2_l = get_transient_couple_target_component_id(FIRST, FOURTH);

   int t1 = get_source_transient_id(FIRST, SECOND);
   printf("Source transient ID of this transient couple: %d \n", t1);

// expected error: index out of bounds
// int error1_t1 = get_transient_couple_source_transient_id(FOURTH, SECOND);
// int error2_t2 = get_transient_couple_source_transient_id(FIRST, FOURTH);

   int t2 = get_target_transient_id(FIRST, SECOND);
   printf("Target transient ID of this transient couple: %d \n", t2);

// expected error: index out of bounds
// int error1_t2 = get_transient_couple_target_transient_id(FOURTH, SECOND);
// int error2_t2 = get_transient_couple_target_transient_id(FIRST, FOURTH);

   int g1 = get_source_grid_id(FIRST, SECOND);
   printf("Source grid ID of this transient couple: %d \n", g1);

// expected error: index out of bounds
// int error1_g1 = get_transient_couple_source_grid_id(FOURTH, SECOND);
// int error2_g1 = get_transient_couple_source_grid_id(FIRST, FOURTH);

   int g2 = get_target_grid_id(FIRST, SECOND);
   printf("Target grid ID of this transient couple: %d \n", g2);

// expected error: index out of bounds
// int error1_g2 = get_transient_couple_target_grid_id(FOURTH, SECOND);
// int error2_g2 = get_transient_couple_target_grid_id(FIRST, FOURTH);

   int multiple = get_period_multiple(FIRST, SECOND);
   printf("Period multiple of this transient couple: %d \n", multiple);

// expected error: index out of bounds
// int error1_multiple = get_period_multiple(FOURTH, SECOND);
// int error2_multiple = get_period_multiple(FIRST, FOURTH);

   int id = get_component_id_of_interpolation_done_by(FIRST, SECOND);
   printf("Interpolation done by component: %d \n", id);

// expected error: index out of bounds
// int error1_id = get_interpolation_done_by_component_id(FOURTH, SECOND);
// int error2_id = get_interpolation_done_by_component_id(FIRST, FOURTH);

   int no_interpolations = get_number_of_interpolations(FIRST, SECOND);
   printf("No. of interpolations: %d \n", no_interpolations);

// expected error: index out of bounds
// int error1_no_i = get_number_of_interpolations(FOURTH, SECOND);
// int error2_no_i = get_number_of_interpolations(FIRST, FOURTH);

   for (i = 0; i < no_interpolations; i++) {
      enum interpolation_list interpolation = get_interpolation(FIRST, SECOND,
            i);
      char* interpolation_name = interpolation_enum_to_string(interpolation);
      printf("Interpolation: %s \n", interpolation_name);
   }

// expected error: index out of bounds
// char* error1_interpolation = get_interpolation(FOURTH, SECOND, FIRST);
// char* error2_interpolation = get_interpolation(FIRST, FOURTH, FIRST);
// char* error3_interpolation = get_interpolation(FIRST, SECOND, FOURTH);

   printf("\n");


   //* destroy ****************************************************************/

	destroy_config_xml();
	return EXIT_SUCCESS;
}
