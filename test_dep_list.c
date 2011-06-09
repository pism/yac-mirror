#include <stdlib.h>
#include <stdio.h>
#include "utils.h"

int main (void) {

   struct dep_list list;

   unsigned num_elements = 4;
   unsigned num_deps_per_element[4] = {1,2,2,4};
   unsigned dependencies[9] = {0, 0,1, 0,2, 0,1,2,3};

   unsigned i;

   // test initialisation of dependency list
   init_dep_list(&list);

   set_dependencies(&list, num_elements, num_deps_per_element, dependencies);

   // test generation of prescan
   {
      unsigned ref_prescan[4] = {0, 1, 3, 5};

      generate_prescan (&list);

      for (i = 0; i < 4; ++i)
         if (list.prescan[i] != ref_prescan[i])
            puts("error in prescan generation");
   }

   // test inversion of dependency list
   {
      struct dep_list inv_list;

      // reference data
      unsigned ref_num_elements = 4;
      unsigned ref_num_deps_per_element[4] = {4,2,2,1};
      unsigned ref_dependencies[9] = {0,1,2,3, 1,3, 2,3, 3};

      invert_dep_list(*(struct const_dep_list *)&list, &inv_list);

      if (inv_list.num_elements != ref_num_elements)
         puts("wrong num_elements after inversion");

      for (i = 0; i < 4; ++i)
         if (inv_list.num_deps_per_element[i] != ref_num_deps_per_element[i])
            puts("wrong num_deps_per_element after inversion");

      for (i = 0; i < 9; ++i)
         if (inv_list.dependencies[i] != ref_dependencies[i])
            puts("wrong dependencies after inversion");

      // test generation of prescan of inverted list
      {
         unsigned ref_prescan[4] = {0, 4, 6, 8};

         for (i = 0; i < 4; ++i)
            if (inv_list.prescan[i] != ref_prescan[i])
               puts("error in prescan generation");
      }
   }

   // test dependency index <--> index + element index conversion
   {

      unsigned ref_idx_element_pair[9][2] = {{0,0}, {1,0},{1,1}, {2,0},{2,2},
                                             {3,0},{3,1},{3,2},{3,3}};
      unsigned index, element;

      for (i = 0; i < 9; ++i) {

         if (get_dependency_index(list, ref_idx_element_pair[i][0], ref_idx_element_pair[i][1])
             != i) puts("error get_dependency_index");

         get_dependency (list, i, &index, &element);

         if (index != ref_idx_element_pair[i][0] || element != ref_idx_element_pair[i][1])
            puts("error get_dependency");
      }
   }

   return (EXIT_SUCCESS);
}
