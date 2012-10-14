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
#define THIRTEENTH    12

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


int is_numeric(const char* s);

int main(void) {

   //* initialization *********************************************************/

   char* xml_filename = "coupling.xml";            // file ok
// char* xml_filename = "../src/xml/couplin.xml";  // file corrupt
//      char* xml_filename = "couplig.xml";             // file not found
   char* schema_filename = "coupling.xsd";
   init_config_xml(xml_filename, schema_filename);

   //* components *************************************************************/

   printf("\nTesting components:\n\n");

   int a = get_number_of_components();
   printf("Number of components: %d\n", a);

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

   int b = get_component_id(FIRST);
   printf("ID of component %d: %d\n", FIRST, b);

// expected error: index out of bounds
// int c_error = get_component_id(FOURTH);

   int c = get_component_id_by_component_name(FIRST_NAME);
   printf("ID of component '%s': %d \n", FIRST_NAME, c);

// expected error: string NULL
// int c_error1 = get_component_id_by_component_name(NULL);
// expected error: string empty
// int c_error2 = get_component_id_by_component_name(EMPTY);
// expected error: none, but return value of component id == -1
// int c_error3 = get_component_id_by_component_name(NON_EXISTENT);
// printf("ID of component '%s': %d \n", NON_EXISTENT, c_error3);

   component* a_component = malloc(sizeof(component));
   get_component(FIRST, a_component);
   printf("Get component %d: name %s and id %d\n", FIRST, a_component->name,
         a_component->global_id);
   free(a_component);

// expected error: index out of bounds
// component* a_error_component = malloc(sizeof(component));
// get_component(FOURTH, a_error_component);

   component* b_component = malloc(sizeof(component));
   get_component_by_component_id(SECOND_ID, b_component);
   printf("Get component by ID %d: name %s and id %d\n", SECOND_ID,
         b_component->name, b_component->global_id);
   free(b_component);

// expected error: no such ID
// component* error_component = malloc(sizeof(component));
// get_component_by_component_id(FOURTH_ID, error_component);

   component* c_component = malloc(sizeof(component));
   get_component_by_component_name(FIRST_NAME, c_component);
   printf("Component by name w/ name %s and id %d\n", c_component->name,
            c_component->global_id);
   free(c_component);

// component* c_error_component = malloc(sizeof(component));
// expected error: string NULL
// get_component_by_component_name(NULL, c_error_component);
// expected error: string empty
// get_component_by_component_name(EMPTY, c_error_component);
// expected error: no such ID
// get_component_by_component_name(NON_EXISTENT, c_error_component);

   char* a_name = get_component_name(FIRST);
   printf("Get component name of %d: %s \n", FIRST, a_name);

// expected error: index out of bounds
// char* a_error_name = get_component_name(FOURTH);

   char* b_name = get_component_name_by_component_id(FIRST_ID);
   printf("Get component name by component ID %d: %s \n", FIRST_ID, b_name);

// expected error: no such ID
// char* b_error_name = get_component_name_by_component_id(FOURTH_ID);

   char* a_model = get_component_model(FIRST);
   printf("Get component model of %d: %s \n", FIRST, a_model);

// expected error: index out of bounds
// char* a_error_model = get_component_model(FOURTH);

   char* b_model = get_component_model_by_component_id(FIRST_ID);
   printf("Get component model by component ID %d: %s \n", FIRST_ID, b_model);

// expected error: no such ID
// char* b_error_model = get_component_model_by_component_id(FOURTH_ID);

   char* a_simulated = get_component_simulated(FIRST);
   printf("Get component simulated of %d: %s \n", FIRST, a_simulated);

// expected error: index out of bounds
// char* a_error_simulated = get_component_simulated(FOURTH);

   char* b_simulated = get_component_simulated_by_component_id(FIRST_ID);
   printf("Get component simulated by ID %d: %s \n", FIRST_ID, b_simulated);

// expected error: no such ID
// char* b_error_simulated = get_component_simulated_by_component_id(FOURTH_ID);

   int a_no_t = get_number_of_transients_in_component(FIRST);
   printf("Get number of transients in component %d: %d \n", FIRST, a_no_t);

// expected error: index out of bounds
// int a_error_no_t = get_number_of_transients_in_component(FOURTH);

   int b_no_t = get_number_of_transients_in_component_by_component_id(FIRST_ID);
   printf("Get number of transients in component by component ID %d: %d \n",
         FIRST_ID, b_no_t);

// expected error: no such ID
// int b_error_no_t = get_number_of_transients_in_component_by_component_id(FOURTH_ID);

   transient* a_transients = malloc(a_no_t * sizeof(transient));
   get_transients_in_component(FIRST, a_transients);
   printf("Get transients in component %d: \n", FIRST);
   int i;
   for (i = 0; i < a_no_t; i++) {
      printf("   Standard name: '%s', ID: %d \n", a_transients[i].name,
            a_transients[i].global_id);
   }
   free(a_transients);

// expected error: index out of bounds
//   transient* a_error_transients = malloc(a_no_t * sizeof(transient));
//   get_transients_in_component(FOURTH, a_error_transients);

   transient* b_transients = malloc(b_no_t * sizeof(transient));
   get_transients_in_component_by_component_id(FIRST_ID, b_transients);
   printf("Get transients in component by ID %d: \n", FIRST_ID);
   for (i = 0; i < b_no_t; i++) {
      printf("   Standard name: '%s', ID: %d \n", b_transients[i].name,
            b_transients[i].global_id);
   }
   free(b_transients);

// expected error: no such ID
//   transient* b_error_transients = malloc(b_no_t * sizeof(transient));
//   get_transients_in_component_by_component_id(FOURTH_ID, b_error_transients);

   int a_no_g = get_number_of_grids(FIRST);
   printf("Number of grids of component %d: %d \n", FIRST, a_no_g);

// expected error: index out of bounds
// int a_error_no_g = get_number_of_grids(FOURTH);

   int b_no_g = get_number_of_grids_by_component_id(FIRST_ID);
   printf("Number of grids of component by ID %d: %d \n", FIRST_ID, b_no_g);

// expected error: no such ID
// int b_error_no_g = get_number_of_grids_by_component_id(FOURTH_ID);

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

   grid* a_grids = malloc(a_no_g * sizeof(grid));
   get_grids(FIRST, a_grids);
   printf("Get grids in component %d: \n", FIRST);
   for (i = 0; i < a_no_g; i++) {
      printf("   Name: '%s', ID: %d \n", a_grids[i].name,
            a_grids[i].global_id);
   }
   free(a_grids);

// expected error: index out of bounds
// grid* a_error_grids = malloc(a_no_g * sizeof(grid));
// get_grids(FOURTH, a_error_grids);

   grid* b_grids = malloc(b_no_g * sizeof(grid));
   get_grids_by_component_id(FIRST_ID, b_grids);
   printf("Get grids in component by component ID %d: \n", FIRST_ID);
   for (i = 0; i < b_no_g; i++) {
      printf("   Name: '%s', ID: %d \n", b_grids[i].name,
                  b_grids[i].global_id);
   }
   free(b_grids);

// expected error: no such ID
// grid* b_error_grids = malloc(b_no_g * sizeof(grid));
// get_grids_by_component_id(FOURTH_ID, b_error_grids);

   grid* c_grid = malloc(sizeof(grid));
   get_grid_by_id(FIRST_ID, c_grid);
   printf("Get grid by ID %d: name '%s', ID %d \n", FIRST_ID, c_grid->name,
         c_grid->global_id);
   free(c_grid);

// expected error: no such ID
// grid* c_error_grid = malloc(sizeof(grid));
// get_grid_by_id(THIRTEENTH_ID, c_error_grid);

   char* grid_name;

   grid_name = get_gridname_by_id(FIRST_ID);
   printf("Get grid name by ID %d: '%s' \n", FIRST_ID, grid_name);

   grid_name = get_gridname_by_id(SECOND_ID);
   printf("Get grid name by ID %d: '%s' \n", SECOND_ID, grid_name);

  //* transients *************************************************************/


   printf("\nTesting transients:\n\n");

   int no_t_total = get_number_of_transients();
   printf("Number of transients: %d \n", no_t_total);

   int t_id = get_transient_id_by_transient_standard_name(
         TRANSIENT_STANDARD_NAME_EXAMPLE);
   printf("Get transient ID by transient standard name '%s': %d \n",
         TRANSIENT_STANDARD_NAME_EXAMPLE, t_id);

   // expected id: -1 (= error)
//   int error_t_id = get_transient_id_by_transient_standard_name(NON_EXISTENT);
//   printf("Transient '%s' has id %d \n", NON_EXISTENT, error_t_id);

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

   transient* a_t = malloc(sizeof(transient));
   get_transient(FIRST, a_t);
   printf("Get transient %d: name '%s', ID %d \n", FIRST, a_t->name,
         a_t->global_id);
   free(a_t);

   // expected error: index out of bounds
//   transient* a_error_t = malloc(sizeof(transient));
//   get_transient(THIRTEENTH, a_error_t);

   transient* t_by_id = malloc(sizeof(transient));
   get_transient_by_id(FIRST_ID, t_by_id);
   printf("Get transient by ID %d: name '%s', ID %d \n", FIRST_ID,
         t_by_id->name, t_by_id->global_id);
   free(t_by_id);

   // expected error: no such ID
//   transient* a_error_t = malloc(sizeof(transient));
//   get_transient_by_id(THIRTEENTH_ID, a_error_t);

   transient* transients = malloc(no_t_total * sizeof(transient));
   get_all_transients(transients);
   printf("Get all transients: \n");
   for (i = 0; i < no_t_total; i++) {
      printf("   Standard name: '%s', ID: %d \n", transients[i].name,
            transients[i].global_id);
   }
   free(transients);



   //* couples ****************************************************************/

   printf("\nTesting couples:\n\n");

   int couples = get_number_of_couples();
   printf("Number of couples: %d\n", couples);

   int first_component_id = get_first_component_id(FIRST);
   printf("First component ID of couple %d: %d \n", FIRST, first_component_id);

// expected error: index out of bounds
// int error_first_component_id = get_first_component_id(FOURTH);

   int second_component_id = get_second_component_id(FIRST);
   printf("Second component ID of couple %d: %d \n", FIRST, second_component_id);

// expected error: index out of bounds
// int error_second_component_id = get_second_component_id(FOURTH);

   int min_per = get_minimal_period(FIRST);
   printf("Minimal period of couple %d: %d \n", FIRST, min_per);

// expected error: index out of bounds
// int error_min_per = get_minimal_period(FOURTH);

   char* unit = get_minimal_period_unit(FIRST);
   printf("Minimal period unit of couple %d: %s \n", FIRST, unit);

// expected error: index out of bounds
// char* error_unit = get_minimal_period_unit(FOURTH);

   int no_t_c = get_number_of_transient_couples(FIRST);
   printf("Number of transient couples of couple %d: %d \n", FIRST, no_t_c);

// expected error: index out of bounds
// int error_no_t_c = get_number_of_transient_couples(FOURTH);

   int t_c_id = get_transient_couple_transient_id(FIRST, FIRST);
   printf("Get transient couple transient ID (of couple %d, transient couple %d): %d \n",
         FIRST, FIRST, t_c_id);

   // expected error: index out of bounds
//   int error_t_c_id = get_transient_couple_transient_id(FOURTH, FIRST);
//   int error_t_c_id = get_transient_couple_transient_id(FIRST, FOURTH);

   transient* t_c_t = malloc(sizeof(transient));
   get_transient_couple_transient(FIRST, FIRST, t_c_t);
   printf("Get transient couple transient (od couple %d, transient %d): standard name '%s', ID %d \n",
         FIRST, FIRST, t_c_t->name, t_c_t->global_id);
   free(t_c_t);

   // expected error: index out of bounds
//   transient* error_t_c_t = malloc(sizeof(transient));
//   get_transient_couple_transient(FOURTH, FIRST, error_t_c_t);
//   get_transient_couple_transient(FIRST, FOURTH, error_t_c_t);

   int k = get_source_component_id(FIRST, SECOND);
   printf("Get source component ID (of couple %d, transient couple %d): %d \n",
         FIRST, SECOND, k);

// expected error: index out of bounds
// int error1_k = get_source_component_id(FOURTH, SECOND);
// int error2_k = get_source_component_id(FIRST, FOURTH);

   int l = get_target_component_id(FIRST, SECOND);
   printf("Get target component ID (of couple %d, transient couple %d): %d \n",
         FIRST, SECOND, l);

// expected error: index out of bounds
// int error1_l = get_target_component_id(FOURTH, SECOND);
// int error2_l = get_target_component_id(FIRST, FOURTH);

   int g1 = get_source_grid_id(FIRST, SECOND);
   printf("Get source grid ID (of couple %d, transient couple %d): %d \n",
         FIRST, SECOND, g1);

// expected error: index out of bounds
// int error1_g1 = get_source_grid_id(FOURTH, SECOND);
// int error2_g1 = get_source_grid_id(FIRST, FOURTH);

   int g2 = get_target_grid_id(FIRST, SECOND);
   printf("Get target grid ID (of couple %d, transient couple %d): %d \n",
         FIRST, SECOND, g2);

// expected error: index out of bounds
// int error1_g2 = get_target_grid_id(FOURTH, SECOND);
// int error2_g2 = get_target_grid_id(FIRST, FOURTH);

   int multiple = get_period_multiple(FIRST, SECOND);
   printf("Get period multiple (of couple %d, transient couple %d): %d \n",
         FIRST, SECOND, multiple);

// expected error: index out of bounds
// int error1_multiple = get_period_multiple(FOURTH, SECOND);
// int error2_multiple = get_period_multiple(FIRST, FOURTH);

   int id = get_component_id_of_interpolation_done_by(FIRST, SECOND);
   printf("Get component ID of interpolation done by (of couple %d, transient couple %d): %d \n",
         FIRST, SECOND, id);

// expected error: index out of bounds
// int error1_id = get_component_id_of_interpolation_done_by(FOURTH, SECOND);
// int error2_id = get_component_id_of_interpolation_done_by(FIRST, FOURTH);

   int no_interpolations = get_number_of_interpolations(FIRST, SECOND);
   printf("Number of interpolations (of couple %d, transient couple %d): %d \n",
         FIRST, SECOND, no_interpolations);

// expected error: index out of bounds
// int error1_no_i = get_number_of_interpolations(FOURTH, SECOND);
// int error2_no_i = get_number_of_interpolations(FIRST, FOURTH);

   printf("Interpolations: \n");
   for (i = 0; i < no_interpolations; i++) {
      enum interpolation_list interpolation = get_interpolation_method(FIRST, SECOND,
            i);
      char* interpolation_name = interpolation_enum_to_string(interpolation);
      printf("   Interpolation #%d: %s \n", i, interpolation_name);
   }

// expected error: index out of bounds
// enum interpolation_list error1_interpolation = get_interpolation(FOURTH, SECOND, FIRST);
// enum interpolation_list error2_interpolation = get_interpolation(FIRST, FOURTH, FIRST);
// enum interpolation_list error3_interpolation = get_interpolation(FIRST, SECOND, FOURTH);

   printf("\n");

   char* num = "hjkl";
   int is_num = is_numeric(num);
   printf("Is num: %d \n", is_num);


   //* destroy ****************************************************************/

   destroy_config_xml();
   return EXIT_SUCCESS;
}
