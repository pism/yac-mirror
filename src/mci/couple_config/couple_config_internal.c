// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include "couple_config_internal.h"

#include "yac_assert.h"
#include "yac_mpi_common.h"

#include "utils_common.h"

#include <limits.h>
#include <string.h>
#include <stdlib.h>

void yac_couple_config_sync_string(
  char const * string_name, char ** string, MPI_Comm comm) {

  int rank;
  MPI_Comm_rank(comm, &rank);
  struct {
    int len;
    int rank;
  } data_pair;
  size_t len = (*string != NULL)?(strlen(*string) + 1):0;
  YAC_ASSERT_F(
    len <= INT_MAX,
    "ERROR(yac_couple_config_sync_string): \"%s\" too long", string_name);
  data_pair.len = (int)len;
  data_pair.rank = rank;

  // determine the broadcaster
  yac_mpi_call(
    MPI_Allreduce(
      MPI_IN_PLACE, &data_pair, 1, MPI_2INT, MPI_MAXLOC, comm), comm);
  if (data_pair.len == 0) return;

  // broadcast string
  char const * string_bak = NULL;
  if (data_pair.rank != rank) {
    string_bak = *string;
    *string = xmalloc((size_t)data_pair.len * sizeof(**string));
  }
  yac_mpi_call(
    MPI_Bcast(*string, data_pair.len, MPI_CHAR, data_pair.rank, comm), comm);

  // check for consistency
  if (data_pair.rank != rank) {
    YAC_ASSERT_F(
      (string_bak == NULL) ||
      !strcmp(string_bak, *string),
      "ERROR(yac_couple_config_sync_string): inconsistent \"%s\" definition "
      "(\"%s\" != \"%s\")", string_name, string_bak, *string);
    free((void*)string_bak);
  }
}

void yac_couple_config_sync_flag_value(
  char const * flag_value_name, enum yac_couple_config_flag_value * flag,
  MPI_Comm comm) {

  int int_flag = (*flag == YAC_COUPLE_CONFIG_FLAG_UNSET)?INT_MAX:((int)*flag);

  // broadcast flag value
  yac_mpi_call(
    MPI_Allreduce(
      MPI_IN_PLACE, &int_flag, 1, MPI_INT, MPI_MIN, comm), comm);

  // if no process has defined a flag value
  if (int_flag == INT_MAX) return;

  // check for consistency
  YAC_ASSERT_F(
    (*flag == YAC_COUPLE_CONFIG_FLAG_UNSET) || ((int)(*flag) == int_flag),
    "ERROR(yac_couple_config_sync_flag_value): "
    "inconsistent \"%s\"-flag definition (%s != %s)",
    flag_value_name,
    ((int_flag == YAC_COUPLE_CONFIG_FLAG_TRUE)?"TRUE":"FALSE"),
    ((*flag == YAC_COUPLE_CONFIG_FLAG_TRUE)?"TRUE":"FALSE"));

  // update flag
  *flag = (enum yac_couple_config_flag_value)int_flag;
}
