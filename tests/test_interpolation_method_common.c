/**
 * @file test_interpolation_method_common.c
 *
 * @copyright Copyright  (C)  2018 DKRZ, MPI-M
 *
 * @version 1.0
 *
 * @author Moritz Hanke <hanke@dkrz.de>
 *         Rene Redler  <rene.redler@mpimet.mpg.de>
 */
/*
 *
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
#include "tests.h"
#include "test_interpolation_method_common.h"

void check_data_request(
  struct interpolation_method_data_request * request,
  struct interpolation_method_data_request * ref_request,
  unsigned num_points_per_subdomain) {

  for (unsigned i = 0; i < num_points_per_subdomain; ++i) {

    if (request[i].num_values != ref_request[i].num_values)  {
      PUT_ERR("wrong number of requested points\n");
      printf("check_data_request subdomain %u : num_values %u != %u\n",
             i, request[i].num_values, ref_request[i].num_values);
    }

    for (unsigned j = 0; j < ref_request[i].num_values; ++j) {

       if (request[i].global_ids[j] != ref_request[i].global_ids[j]) {
          PUT_ERR("wrong global_id requested\n");
          printf("check_data_request subdomain %u global_id %u : %d %d\n",
                 i, j, request[i].global_ids[j], ref_request[i].global_ids[j]);
       }

       if (request[i].ranks[j] != ref_request[i].ranks[j]) {
          PUT_ERR("point from wrong rank requested\n");
          printf("check_data_request subdomain %u rank %u : %d %d\n",
                 i, j, request[i].ranks[j], ref_request[i].ranks[j]);
       }
    }
  }
}

void delete_interpolation_method_data_request_stack(
  struct interpolation_method_data_request * request,
  unsigned num_points_per_subdomain) {

  if (request != NULL) {

    for (unsigned i = 0; i < num_points_per_subdomain; ++i) {
      free(request[i].global_ids);
      free(request[i].ranks);
    }
  }
}

