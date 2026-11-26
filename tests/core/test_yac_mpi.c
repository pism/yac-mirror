// Copyright (c) 2025 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mpi.h>
#include "tests.h"
#include "yac_mpi_internal.h"

/** \file test_yac_mpi.c
 *  \test
 * This test checks the yac_string_get_pack_size, yac_string_pack,
 * and yac_string_unpack functions, yac_mpi_pack_size, and the
 * yac_mpi_buffer functions.
 */

// The test with a total buffer size above INT_MAX allocates more than
// 2 GiB per process, which is too much for a regular unit test. It is
// always compiled, but only executed if RUN_TEST_ABOVE_INT_MAX is set
// to a non-zero value.
enum {RUN_TEST_ABOVE_INT_MAX = 0};

static void test_buffer_above_int_max(void) {

  size_t const buffer_size = (size_t)INT_MAX + 1;
  void * buffer = malloc(buffer_size);
  if (buffer == NULL) {
    PUT_ERR("allocation of buffer above INT_MAX failed");
    return;
  }
  int const value = 42;

  struct yac_mpi_buffer buf = yac_mpi_buffer_init(buffer, buffer_size);
  if ((buf.remaining != buffer_size) || (buf.unit_size != INT_MAX)) {
    PUT_ERR("yac_mpi_buffer_init (above INT_MAX)");
  }
  yac_mpi_buffer_pack(&buf, &value, 1, MPI_INT, MPI_COMM_WORLD);
  int const position = buf.position;
  yac_mpi_buffer_next_unit(&buf);
  size_t const next_remaining = buffer_size - (size_t)position;
  if ((buf.remaining != next_remaining) ||
      (buf.unit_size != (int)next_remaining)) {
    PUT_ERR("yac_mpi_buffer_next_unit (below INT_MAX)");
  }

  int unpacked_value;
  buf = yac_mpi_buffer_init(buffer, buffer_size);
  yac_mpi_buffer_unpack(&buf, &unpacked_value, 1, MPI_INT, MPI_COMM_WORLD);
  if ((unpacked_value != value) || (buf.position != position)) {
    PUT_ERR("yac_mpi_buffer_unpack (above INT_MAX)");
  }
  free(buffer);
}

int main(void) {

  MPI_Init(NULL, NULL);

  int comm_rank;
  MPI_Comm_rank(MPI_COMM_WORLD, &comm_rank);

  // Test 1: Normal string (incl. empty one)
  {
    char const * test_strings[] = {
      "Hello, YAC!",
      "",
      "This is a longer test string to check packing and unpacking "
      "functionality."
    };
    enum {
      NUM_TEST_STRINGS = sizeof(test_strings) / sizeof(test_strings[0])};

    for (size_t str_idx = 0; str_idx < NUM_TEST_STRINGS; ++str_idx) {
      for (int allow_null = 0; allow_null <= 1; ++allow_null) {

        const char *test_str = test_strings[str_idx];
        size_t pack_size =
          yac_string_get_pack_size("test", test_str, MPI_COMM_WORLD, allow_null);
        void *buffer = malloc(pack_size);
        int pos = 0;
        yac_string_pack(
          "test", test_str, buffer, (int)pack_size, &pos, MPI_COMM_WORLD,
          allow_null);

        pos = 0;
        char *unpacked =
          yac_string_unpack(buffer, (int)pack_size, &pos, MPI_COMM_WORLD);

        if (!unpacked || strcmp(unpacked, test_str) != 0) {
          PUT_ERR("Normal string pack/unpack");
        }
        free(unpacked);
        free(buffer);
      } // for allow_null
    } // for str_idx
  }

  // Test 2: NULL string with allow_null = 1
  {
    int allow_null = 1;
    size_t pack_size =
    yac_string_get_pack_size("test", NULL, MPI_COMM_WORLD, allow_null);
    void *buffer = malloc(pack_size);
    int pos = 0;
    yac_string_pack(
      "test", NULL, buffer, (int)pack_size, &pos, MPI_COMM_WORLD, allow_null);

    pos = 0;
    char *unpacked =
      yac_string_unpack(buffer, (int)pack_size, &pos, MPI_COMM_WORLD);
    if (unpacked != NULL) {
      PUT_ERR("FAILED: NULL string pack/unpack");
    }
    free(buffer);
  }

  // Test 3: yac_mpi_pack_size
  {
    int ref_pack_size;
    MPI_Pack_size(3, MPI_DOUBLE, MPI_COMM_WORLD, &ref_pack_size);
    if (yac_mpi_pack_size(3, MPI_DOUBLE, MPI_COMM_WORLD) != ref_pack_size) {
      PUT_ERR("yac_mpi_pack_size");
    }
  }

  // Test 4: yac_mpi_buffer with several packing units
  {
    enum {NUM_UNITS = 4, MAX_NUM_VALUES = NUM_UNITS - 1};
    int const int_pack_size = yac_mpi_pack_size(1, MPI_INT, MPI_COMM_WORLD);
    int const double_pack_size =
      yac_mpi_pack_size(MAX_NUM_VALUES, MPI_DOUBLE, MPI_COMM_WORLD);
    size_t const buffer_size =
      (size_t)NUM_UNITS * (size_t)(int_pack_size + double_pack_size);
    void * buffer = malloc(buffer_size);

    // unit i: number of values i, values 10*i+j
    int unit_sizes[NUM_UNITS];
    struct yac_mpi_buffer buf = yac_mpi_buffer_init(buffer, buffer_size);
    if ((buf.unit != buffer) || (buf.remaining != buffer_size) ||
        (buf.unit_size != (int)buffer_size) || (buf.position != 0)) {
      PUT_ERR("yac_mpi_buffer_init");
    }
    for (int i = 0; i < NUM_UNITS; ++i) {
      double values[MAX_NUM_VALUES];
      for (int j = 0; j < i; ++j) {
        values[j] = (double)(10 * i + j);
      }
      yac_mpi_buffer_pack(&buf, &i, 1, MPI_INT, MPI_COMM_WORLD);
      yac_mpi_buffer_pack(&buf, values, i, MPI_DOUBLE, MPI_COMM_WORLD);
      unit_sizes[i] = buf.position;
      unsigned char * const next_unit = buf.unit + buf.position;
      size_t const next_remaining = buf.remaining - (size_t)buf.position;
      yac_mpi_buffer_next_unit(&buf);
      if ((buf.unit != next_unit) || (buf.remaining != next_remaining) ||
          (buf.unit_size != (int)next_remaining) || (buf.position != 0)) {
        PUT_ERR("yac_mpi_buffer_next_unit after pack");
      }
    }
    size_t const packed_size = buffer_size - buf.remaining;

    buf = yac_mpi_buffer_init(buffer, packed_size);
    for (int i = 0; i < NUM_UNITS; ++i) {
      int num_values;
      double values[MAX_NUM_VALUES];
      yac_mpi_buffer_unpack(&buf, &num_values, 1, MPI_INT, MPI_COMM_WORLD);
      if (num_values != i) {
        PUT_ERR("yac_mpi_buffer_unpack (count)");
        break;
      }
      yac_mpi_buffer_unpack(
        &buf, values, num_values, MPI_DOUBLE, MPI_COMM_WORLD);
      for (int j = 0; j < num_values; ++j) {
        if (values[j] != (double)(10 * i + j)) {
          PUT_ERR("yac_mpi_buffer_unpack (values)");
        }
      }
      if (buf.position != unit_sizes[i]) {
        PUT_ERR("yac_mpi_buffer_unpack (unit size)");
      }
      yac_mpi_buffer_next_unit(&buf);
    }
    if (buf.remaining != 0) {
      PUT_ERR("yac_mpi_buffer_next_unit (end of buffer)");
    }
    free(buffer);
  }

  // Test 5: yac_mpi_buffer with a total size above INT_MAX
  // (disabled by default, see RUN_TEST_ABOVE_INT_MAX)
  if (RUN_TEST_ABOVE_INT_MAX) {
    test_buffer_above_int_max();
  }

  MPI_Finalize();
  return TEST_EXIT_CODE;
}
