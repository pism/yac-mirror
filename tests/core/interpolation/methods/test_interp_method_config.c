// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include "interpolation/methods/interp_method_config.h"
#include "interpolation/methods/interp_method_config_internal.h"
#include "tests.h"
#include "interpolation/methods/interp_method_avg.h"

/**
 * \file
 * \brief Unit tests for interp_method_config
 *        (interpolation method configuration)
 *
 * \test
 *   Basic test for interp_method_config.
 */

int main(void) {

  MPI_Init(NULL, NULL);

  { // Basic test with average interpolation method configuration
    struct yac_interp_method_avg_config avg_cfg = {
      .weight_type = YAC_INTERP_AVG_ARITHMETIC,
      .partial_coverage = 0
    };
    struct interp_method_config *config =
      yac_interp_method_config_avg_new(&avg_cfg);
    if (!config) PUT_ERR("avg_create failed");

    // Test copy
    struct interp_method_config *copy = interp_method_config_copy(config);
    if (!copy) PUT_ERR("copy failed");

    // Test compare (identical)
    if (interp_method_config_compare(config, copy) != 0)
      PUT_ERR("compare failed");

    // Test compare (different partial_coverage)
    struct yac_interp_method_avg_config avg_cfg2 = {
      .weight_type = YAC_INTERP_AVG_ARITHMETIC,
      .partial_coverage = 1
    };
    struct interp_method_config *config2 =
      yac_interp_method_config_avg_new(&avg_cfg2);
    if (!config2) PUT_ERR("avg_create failed (config2)");
    if (interp_method_config_compare(config, config2) == 0)
      PUT_ERR("compare should detect difference");
    interp_method_config_delete(config2);


    // Extract config and compare to avg_cfg
    struct yac_interp_method_avg_config extracted_cfg;
    interp_method_config_get(config, &extracted_cfg);
    if (extracted_cfg.weight_type != avg_cfg.weight_type ||
        extracted_cfg.partial_coverage != avg_cfg.partial_coverage)
      PUT_ERR("config_get did not return expected values");

    struct interp_method * interp_stack[2] =
      {interp_method_config_generate(config), NULL};
    if (interp_stack[0] == NULL) PUT_ERR("generate should not return NULL");

    yac_interp_method_delete(interp_stack);
    interp_method_config_delete(copy);
    interp_method_config_delete(config);
  }

  { // Basic test for pack/unpack with average config
    struct yac_interp_method_avg_config avg_cfg = {
      .weight_type = YAC_INTERP_AVG_ARITHMETIC,
      .partial_coverage = 0
    };
    struct interp_method_config *send_config =
      yac_interp_method_config_avg_new(&avg_cfg);
    if (!send_config) PUT_ERR("avg_create failed");
    size_t pack_size =
      interp_method_config_get_pack_size(send_config, MPI_COMM_SELF);
    int mpi_pack_size = (int)pack_size;
    void *sendbuf = malloc(mpi_pack_size);
    void *recvbuf = malloc(mpi_pack_size);
    int pos = 0;
    interp_method_config_pack(
      send_config, sendbuf, mpi_pack_size, &pos, MPI_COMM_SELF);
    MPI_Sendrecv(
      sendbuf, mpi_pack_size, MPI_PACKED, 0, 0,
      recvbuf, mpi_pack_size, MPI_PACKED, 0, 0,
      MPI_COMM_SELF, MPI_STATUS_IGNORE);
    int rpos = 0;
    struct interp_method_config *recv_config =
      interp_method_config_unpack(recvbuf, mpi_pack_size, &rpos, MPI_COMM_SELF);
    if (!recv_config) PUT_ERR("avg_unpack failed");
    if (interp_method_config_compare(send_config, recv_config) != 0)
      PUT_ERR("compare failed");
    free(sendbuf);
    free(recvbuf);
    interp_method_config_delete(send_config);
    interp_method_config_delete(recv_config);
  }

  MPI_Finalize();
  return TEST_EXIT_CODE;
}
