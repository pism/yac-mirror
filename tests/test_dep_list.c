/**
 * @file test_dep_list.c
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
 *
 */

#include <string.h>
#include "tests.h"
#include "dep_list.h"
#include "test_common.h"
#include "communicator_local.h"

int main (void) {

   struct communicator * comm = yac_local_comm_new();

   //---------------
   // setup
   //---------------

   struct dep_list list;

   size_t num_elements = 4;
   size_t num_deps_per_element[4] = {1,2,2,4};
   size_t * p_num_deps_per_element;
   unsigned dependencies[9] = {0, 0,1, 0,2, 0,1,2,3};
   unsigned * p_dependencies;

   // test initialisation of dependency list
   yac_init_dep_list(&list);

   p_num_deps_per_element = TO_POINTER(num_deps_per_element);
   p_dependencies = TO_POINTER(dependencies);
   yac_set_dependencies(
      &list, num_elements, p_num_deps_per_element, p_dependencies);

   //---------------
   // testing
   //---------------

   // test inversion of dependency list
   {
      struct dep_list inv_list;

      // reference data
      size_t ref_num_elements = 4;
      size_t ref_num_deps_per_element[4] = {4,2,2,1};
      unsigned ref_dependencies[9] = {0,1,2,3, 1,3, 2,3, 3};

      yac_invert_dep_list(list, &inv_list);

      if (inv_list.num_elements != ref_num_elements)
         PUT_ERR("wrong num_elements after inversion\n")

      for (size_t i = 0; i < 4; ++i)
         if (inv_list.num_deps_per_element[i] != ref_num_deps_per_element[i])
            PUT_ERR("wrong num_deps_per_element after inversion\n")

      for (size_t i = 0; i < 9; ++i)
         if (inv_list.dependencies[i] != ref_dependencies[i])
            PUT_ERR("wrong dependencies after inversion\n")

      // test generation of prescan of inverted list
      {
         size_t ref_prescan[4] = {0, 4, 6, 8};

         for (size_t i = 0; i < 4; ++i)
            if (inv_list.prescan[i] != ref_prescan[i])
               PUT_ERR("error in prescan generation\n")
      }

      yac_free_dep_list(&inv_list);
   }

   // test dependency index <--> index + element index conversion
   {

      unsigned ref_idx_element_pair[9][2] = {{0,0}, {1,0},{1,1}, {2,0},{2,2},
                                             {3,0},{3,1},{3,2},{3,3}};

      for (size_t i = 0; i < 9; ++i) {

         if (yac_get_dependency_index(
                list, (size_t)ref_idx_element_pair[i][0],
                ref_idx_element_pair[i][1]) != i)
            PUT_ERR("error get_dependency_index\n")

         size_t index;
         unsigned element;
         yac_get_dependency (list, i, &index, &element);

         if (index != (size_t)ref_idx_element_pair[i][0] ||
             element != ref_idx_element_pair[i][1])
            PUT_ERR("error get_dependency\n")
      }
   }

   { // test remove_dependencies_of_elements
      struct dep_list temp_list;
      size_t element_to_remove = 2;

      yac_init_dep_list(&temp_list);
      yac_copy_dep_list(list, &temp_list);

      yac_remove_dependencies_of_elements(&temp_list, &element_to_remove, 1);

      size_t ref_num_deps_per_element[4] = {1,2,0,4};
      unsigned ref_dependencies[7] = {0, 0,1, 0,1,2,3};

      if (temp_list.num_elements != 4)
         PUT_ERR("wrong num_elements after removing element\n")

      for (size_t i = 0; i < 4; ++i)
         if (temp_list.num_deps_per_element[i] != ref_num_deps_per_element[i])
            PUT_ERR("wrong num_deps_per_element after removing element\n")

      for (size_t i = 0; i < 7; ++i)
         if (temp_list.dependencies[i] != ref_dependencies[i])
            PUT_ERR("wrong dependencies after removing element\n")

      yac_free_dep_list(&temp_list);
   }

   { // test remove_dependencies
      struct dep_list temp_list;
      unsigned index_to_remove = 0;

      yac_init_dep_list(&temp_list);
      yac_copy_dep_list(list, &temp_list);

      yac_remove_dependencies(&temp_list, &index_to_remove, 1);

      size_t ref_num_deps_per_element[4] = {0,1,1,3};
      unsigned ref_dependencies[5] = {1, 2, 1,2,3};

      if (temp_list.num_elements != 4)
         PUT_ERR("wrong num_elements after removing indices\n")

      for (size_t i = 0; i < 4; ++i)
         if (temp_list.num_deps_per_element[i] != ref_num_deps_per_element[i])
            PUT_ERR("wrong num_deps_per_element after removing indices\n")

      for (size_t i = 0; i < 5; ++i)
         if (temp_list.dependencies[i] != ref_dependencies[i])
            PUT_ERR("wrong dependencies after removing indices\n")

      yac_free_dep_list(&temp_list);
   }

   { // test add_dependencies
      struct dep_list temp_list;

      yac_init_dep_list(&temp_list);
      yac_copy_dep_list(list, &temp_list);

      unsigned new_dependencies[2] = {2,3};

      yac_add_dependencies(&temp_list, 1, 2, new_dependencies);

      size_t ref_num_deps_per_element[4] = {1,4,2,4};
      unsigned ref_dependencies[11] = {0, 0,1,2,3, 0,2, 0,1,2,3};

      if (temp_list.num_elements != 4)
         PUT_ERR("wrong num_elements after removing adding dependencies\n")

      if (yac_get_total_num_dependencies(temp_list) != 11)
         PUT_ERR("wrong total number of dependencies after adding dependencies\n")

      for (size_t i = 0; i < 4; ++i)
         if (temp_list.num_deps_per_element[i] != ref_num_deps_per_element[i])
            PUT_ERR("wrong num_deps_per_element after adding dependencies\n")

      for (size_t i = 0; i < 11; ++i)
         if (temp_list.dependencies[i] != ref_dependencies[i])
            PUT_ERR("wrong dependencies after removing adding dependencies\n")

      yac_free_dep_list(&temp_list);
   }

   { // test add_dependencies
      struct dep_list temp_list;

      yac_init_dep_list(&temp_list);
      yac_copy_dep_list(list, &temp_list);

      unsigned new_dependencies[2][2] = {{1,2},{4,5}};

      yac_add_dependencies(&temp_list, 0, 2, new_dependencies[0]);
      yac_add_dependencies(&temp_list, 3, 2, new_dependencies[1]);

      size_t ref_num_deps_per_element[4] = {3,2,2,6};
      unsigned ref_dependencies[13] = {0,1,2, 0,1, 0,2, 0,1,2,3,4,5};

      if (temp_list.num_elements != 4)
         PUT_ERR("wrong num_elements after removing adding dependencies\n")

      if (yac_get_total_num_dependencies(temp_list) != 13)
         PUT_ERR("wrong total number of dependencies after adding dependencies\n")

      for (size_t i = 0; i < 4; ++i)
         if (temp_list.num_deps_per_element[i] != ref_num_deps_per_element[i])
            PUT_ERR("wrong num_deps_per_element after adding dependencies\n")

      for (size_t i = 0; i < 1; ++i)
         if (temp_list.dependencies[i] != ref_dependencies[i])
            PUT_ERR("wrong dependencies after removing adding dependencies\n")

      yac_free_dep_list(&temp_list);
   }

   { // test packing and unpacking of dep_list
      struct dep_list unpacked_list[2];

      int pack_buffer_size = 0;
      for (size_t i = 0; i < 2; ++i)
        pack_buffer_size += yac_dep_list_pack_size(list, comm);

      void * pack_buffer = malloc(pack_buffer_size);

      int position = 0;
      for (size_t i = 0; i < 2; ++i)
         yac_pack_dep_list(
            list, pack_buffer, pack_buffer_size, &position, comm);

      position = 0;

      for (size_t i = 0; i < 2; ++i) {

         unpacked_list[i] =
            yac_unpack_dep_list(pack_buffer, pack_buffer_size, &position, comm);

         if (unpacked_list[i].num_elements != num_elements)
            PUT_ERR("wrong num_elements after unpacking\n")

         for (size_t j = 0; j < 4; ++j)
            if (unpacked_list[i].num_deps_per_element[j] !=
                (size_t)(num_deps_per_element[j]))
               PUT_ERR("wrong num_deps_per_element after unpacking\n")

         for (size_t j = 0; j < 9; ++j)
            if (unpacked_list[i].dependencies[j] != dependencies[j])
               PUT_ERR("wrong dependencies after unpacking\n")
      }

      //---------------
      // cleanup
      //---------------

      yac_free_dep_list(unpacked_list+0);
      yac_free_dep_list(unpacked_list+1);
      free(pack_buffer);
   }

   { // test packing and unpacking of an empty dep_list

      struct dep_list empty_list;

      yac_init_dep_list(&empty_list);

      struct dep_list unpacked_list[2];

      int pack_buffer_size = 0;
      for (size_t i = 0; i < 2; ++i)
        pack_buffer_size += yac_dep_list_pack_size(empty_list, comm);

      void * pack_buffer = malloc(pack_buffer_size);

      int position = 0;
      for (size_t i = 0; i < 2; ++i)
         yac_pack_dep_list(
            empty_list, pack_buffer, pack_buffer_size, &position, comm);

      position = 0;

      for (size_t i = 0; i < 2; ++i) {

         unpacked_list[i] =
            yac_unpack_dep_list(pack_buffer, pack_buffer_size, &position, comm);

         if (unpacked_list[i].num_elements != 0)
            PUT_ERR("wrong num_elements after unpacking\n")

         if (unpacked_list[i].num_deps_per_element != NULL)
            PUT_ERR("wrong num_deps_per_element after unpacking\n")

         if (unpacked_list[i].dependencies != NULL)
            PUT_ERR("wrong dependencies after unpacking\n")
      }

      //---------------
      // cleanup
      //---------------

      yac_free_dep_list(unpacked_list+0);
      yac_free_dep_list(unpacked_list+1);
      free(pack_buffer);
   }

   yac_free_dep_list(&list);

   yac_free_communicator(comm);
   yac_comm_finalize();

   return TEST_EXIT_CODE;
}
