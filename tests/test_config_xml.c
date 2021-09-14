/**
 * @file test_config_xml.c
 *
 * @copyright Copyright  (C)  2021 DKRZ, MPI-M
 *
 * @author Teresa Holfeld <teresa.holfeld@mpimet.mpg.de>
 *         Moritz Hanke <hanke@dkrz.de>
 *
 */
/*
 * Keywords:
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler <rene.redler@mpimet.mpg.de>
 * URL: https://dkrz-sw.gitlab-pages.dkrz.de/yac/
 *
 * This file is part of YAC.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are  permitted provided that the following conditions are
 * met:
 *
 * Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
 *
 * Redistributions in binary form must reproduce the above copyright
 * notice, this list of conditions and the following disclaimer in the
 * documentation and/or other materials provided with the distribution.
 *
 * Neither the name of the DKRZ GmbH nor the names of its contributors
 * may be used to endorse or promote products derived from this software
 * without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS
 * IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
 * TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
 * PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER
 * OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "tests.h"
#include "utils.h"
#include "xml/config_xml.h"
#include "xml/interpolation_enum.h"

/**
 * Executes all given interface functions. Based on examples/config_xml_example.c
 * written by Teresa Holfeld.
 *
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
#define SIXTH_ID       6
#define THIRTEENTH_ID 13

// constants for component names
static const char FIRST_NAME[] = "ICON-ocean";
//static const char EMPTY[] = "";   // enable for testing for errors
static const char NON_EXISTENT[] = "Non-existent";
static const char TRANSIENT_STANDARD_NAME_EXAMPLE[] = "sea_surface_temperature";

int main(void) {
   //* initialization *********************************************************/

   char * xml_filename = "coupling.xml"; // file ok
   char * schema_filename = "coupling.xsd";
   struct yac_couple_config * couple_config =
      yac_couple_config_xml_new(xml_filename, schema_filename);

   //* components *************************************************************/

#ifdef VERBOSE
   printf("\nTesting components:\n\n");
#endif

   size_t a = yac_couple_config_get_num_components(couple_config);
#ifdef VERBOSE
   printf("Number of components: %d\n", (int)a);
#endif
   if ( a != 3 ) PUT_ERR ("ERROR: unexpected number of components.\n");

   int b = yac_couple_config_get_component_id(couple_config, FIRST);
#ifdef VERBOSE
   printf("ID of component %d: %d\n", FIRST, b);
#endif
   if ( b != 1 ) PUT_ERR ("ERROR: ERROR: unexpected component id.\n");

   int c =
      yac_couple_config_get_component_id_by_name(couple_config, FIRST_NAME);
#ifdef VERBOSE
   printf("ID of component '%s': %d \n", FIRST_NAME, c);
#endif
   if ( c != 1 ) PUT_ERR ("ERROR: ERROR: unexpected component id.\n");

   const char * a_name =
     yac_couple_config_get_component_name(couple_config, FIRST);
#ifdef VERBOSE
   printf("Get component name of %d: %s \n", FIRST, a_name);
#endif
   if (strcmp(a_name, "ICON-ocean"))
      PUT_ERR ("ERROR: ERROR: unexpected component name.\n");

   const char * b_name =
      yac_couple_config_get_component_name_by_id(couple_config, FIRST_ID);
#ifdef VERBOSE
   printf("Get component name by component ID %d: %s \n", FIRST_ID, b_name);
#endif
   if (strcmp(b_name, "ICON-ocean"))
      PUT_ERR ("ERROR: ERROR: unexpected component name.\n");

   size_t collection_size =
     yac_couple_config_get_transient_collection_size(
       couple_config, FIRST, SECOND);
#ifdef VERBOSE
   printf(
      "Get collection size of couple index %d and transient index %d: %d \n",
      FIRST, SECOND, (int)collection_size);
#endif
   if ( collection_size != 4 )
      PUT_ERR ("ERROR: unexpected collection_size.\n");

   //* transients *************************************************************/

#ifdef VERBOSE
   printf("\nTesting transients:\n\n");
#endif

   int t_id =
      yac_couple_config_get_transient_id_by_transient_name(
         couple_config, TRANSIENT_STANDARD_NAME_EXAMPLE);
#ifdef VERBOSE
   printf("Get transient ID by transient standard name '%s': %d \n",
         TRANSIENT_STANDARD_NAME_EXAMPLE, t_id);
#endif
   if ( t_id != 1 ) PUT_ERR ("ERROR: unexpected transient_id.\n");

   const char * a_standard_name =
      yac_couple_config_get_transient_name(couple_config, FIRST, FIRST);
#ifdef VERBOSE
   printf("Get transient standard name by couple index %d and "
          "transient index %d: %s \n", FIRST, FIRST, a_standard_name);
#endif
   if (strcmp(a_standard_name, "sea_surface_temperature"))
      PUT_ERR ("ERROR: wrong transient standard name.\n");
   free((void*)a_standard_name);

   //* grids ******************************************************************/

#ifdef VERBOSE
   printf("\nTesting grids:\n\n");
#endif

   //* dates and timestep *****************************************************/

#ifdef VERBOSE
   printf("\nTesting dates and timestep:\n\n");
#endif

   const char * start_date =
      yac_couple_config_get_start_datetime(couple_config);
#ifdef VERBOSE
   printf("Start date: %s \n", start_date);
#endif
   if (strcmp(start_date, "2008-03-09T16:05:07"))
      PUT_ERR ("ERROR: wrong start date.\n");

   const char * end_date = yac_couple_config_get_end_datetime(couple_config);
#ifdef VERBOSE
   printf("End date: %s \n", end_date);
#endif
   if (strcmp(end_date, "2008-03-10T16:05:07") == 1)
      PUT_ERR ("ERROR: wrong end date.\n");

   enum yac_time_unit_type unit =
      yac_couple_config_get_timestep_unit(couple_config);
#ifdef VERBOSE
   switch (unit) {
   case C_SECOND:
      printf("Timestep unit: C_SECOND \n");
      break;
   case C_MINUTE:
      printf("Timestep unit: C_MINUTE \n");
      break;
   case C_HOUR:
      printf("Timestep unit: C_HOUR \n");
      break;
   case C_DAY:
      printf("Timestep unit: C_DAY \n");
      break;
   case C_MONTH:
      printf("Timestep unit: C_MONTH \n");
      break;
   case C_YEAR:
      printf("Timestep unit: C_YEAR \n");
      break;
   case C_MILLISECOND:
      printf("Timestep unit: C_MILLISECOND \n");
      break;
   default:
      printf("Error: timestep unit undefined. \n");
      break;
   }
#else
   switch (unit) {
   case C_SECOND:
   case C_MINUTE:
   case C_HOUR:
   case C_DAY:
   case C_MONTH:
   case C_YEAR:
   case C_MILLISECOND:
      break;
   default:
	  PUT_ERR ("ERROR: timestep unit undefined..\n");
      break;
   }
#endif

   //* couples ****************************************************************/

#ifdef VERBOSE
   printf("\nTesting couples:\n\n");
#endif

   size_t num_couples = yac_couple_config_get_num_couples(couple_config);
#ifdef VERBOSE
   printf("Number of couples: %d\n", (int)num_couples);
#endif
   if ( num_couples != 1 ) PUT_ERR ("ERROR: unexpected number of couples.\n");

   size_t no_t_c =
     yac_couple_config_get_num_couple_transients(couple_config, FIRST);
#ifdef VERBOSE
   printf("Number of transient couples of couple %d: %d \n",
          FIRST, (int)no_t_c);
#endif
   if ( no_t_c != 2 )
      PUT_ERR ("ERROR: unexpected number of transient couples.\n");

   int src_comp_id, tgt_comp_id;
   yac_couple_config_get_transient_component_ids(
     couple_config, FIRST, SECOND, &src_comp_id, &tgt_comp_id);
#ifdef VERBOSE
   printf("Get source component ID (of couple %d, transient couple %d): %d \n",
         FIRST, SECOND, src_comp_id);
#endif
   if ( src_comp_id != 2 ) PUT_ERR ("ERROR: unexpected ID.\n");

#ifdef VERBOSE
   printf("Get target component ID (of couple %d, transient couple %d): %d \n",
         FIRST, SECOND, tgt_comp_id);
#endif
   if ( tgt_comp_id != 1 ) PUT_ERR ("ERROR: unexpected ID.\n");

   char const * source_timestep_str;
   int sourcelag;
   yac_couple_config_get_source_timestep(
     couple_config, FIRST, FIRST, &source_timestep_str, &sourcelag);
   int source_timestep = atoi(source_timestep_str);
#ifdef VERBOSE
   printf("Get source timestep (of couple %d, transient couple %d): %d \n",
         FIRST, FIRST, source_timestep);
   printf(
      "Get source timelag (of couple %d, transient couple %d): %d \n",
      FIRST, FIRST, sourcelag);
#endif
   if ( source_timestep != 10 ) PUT_ERR ("ERROR: unexpected timestep.\n");
   if ( sourcelag != 0 ) PUT_ERR ("ERROR: unexpected lag.\n");

   char const * target_timestep_str;
   int targetlag;
   yac_couple_config_get_target_timestep(
     couple_config, FIRST, FIRST, &target_timestep_str, &targetlag);
   int target_timestep = atoi(target_timestep_str);
#ifdef VERBOSE
   printf("Get target timestep (of couple %d, transient couple %d): %d \n",
            FIRST, FIRST, target_timestep);
   printf(
      "Get target timelag (of couple %d, transient couple %d): %d \n",
      FIRST, FIRST, targetlag);
#endif
   if ( target_timestep != 20 ) PUT_ERR ("ERROR: unexpected timestep.\n");
   if ( targetlag != 0 ) PUT_ERR ("ERROR: unexpected lag.\n");

   int coupling_period =
    atoi(yac_couple_config_get_coupling_period(couple_config, FIRST, SECOND));
#ifdef VERBOSE
   printf("Get coupling period (of couple %d, transient couple %d): %d \n",
         FIRST, SECOND, coupling_period);
#endif
   if ( coupling_period != 60 )
      PUT_ERR ("ERROR: unexpected coupling_period.\n");

   enum yac_reduction_type o =
      yac_couple_config_get_coupling_period_operation(
         couple_config, FIRST, SECOND);
#ifdef VERBOSE
   if (o == ACCUMULATE) {
      printf(
         "Get coupling period operation (of couple %d, transient couple %d): "
         "accumulate \n", FIRST, SECOND);
   } else if (o == TIME_AVERAGE) {
      printf(
         "Get coupling period operation (of couple %d, transient couple %d): "
         "average \n", FIRST, SECOND);
   } else if (o == INSTANT) {
      printf(
         "Get coupling period operation (of couple %d, transient couple %d): "
         "none \n", FIRST, SECOND);
   }
#endif
   if (o != ACCUMULATE) PUT_ERR ("ERROR: unexpected time operation.\n");

   struct yac_interp_stack_config interp_stack =
     yac_couple_config_get_interp_stack(couple_config, FIRST, SECOND);
#ifdef VERBOSE
   printf("Number of interpolations (of couple %d, transient couple %d): %d \n",
         FIRST, SECOND, (int)(interp_stack.size));
#endif
   if ( interp_stack.size != 3 )
      PUT_ERR ("ERROR: wrong number of interpolations.\n");

   for (size_t i = 0; i < interp_stack.size; i++) {
      enum yac_interpolation_list interpolation =
        interp_stack.config[i].general.type;
      char * interpolation_name =
         yac_interpolation_enum_to_string(interpolation);
#ifdef VERBOSE
      printf("   Interpolation #%d: %s \n", i, interpolation_name);
#endif
      if ( i == 0 && strcmp(interpolation_name, "average") )
         PUT_ERR ("ERROR: interp_stack.config[i].general.type average\n");
      if ( i == 1 && strcmp(interpolation_name, "n-nearest_neighbor") )
         PUT_ERR (
            "ERROR: interp_stack.config[i].general.type n-nearest_neighbor\n");
      if ( i == 2 && strcmp(interpolation_name, "conservative") )
         PUT_ERR ("ERROR: interp_stack.config[i].general.type conservative\n");
   }
   free(interp_stack.config);

   //* destroy ****************************************************************/

   yac_couple_config_delete(couple_config);
   return TEST_EXIT_CODE;
}

