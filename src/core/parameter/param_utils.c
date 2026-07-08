// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "parameter/param.h"
#include "parameter/param_utils.h"
#include "utils_common.h"
#include "yac_assert.h"
#include "yac_mpi_internal.h"

/**
 * @brief Get the size in bytes required to pack a given number of elements of
 *        a specified MPI datatype using MPI_Pack_size.
 */
static size_t get_mpi_pack_size(
  int count, MPI_Datatype datatype, MPI_Comm comm) {

  int pack_size = 0;
  yac_mpi_call(MPI_Pack_size(count, datatype, comm, &pack_size), comm);

  return (size_t)pack_size;
}

/**
 * @brief Get a dynamically allocated copy of the scalar string value of a
 *        parameter.
 *
 * This function attempts to retrieve the scalar string value of the given
 * parameter. It dynamically allocates a buffer to hold the string and resizes
 * it if necessary. The caller is responsible for freeing the returned string.
 *
 * @param param The parameter from which to retrieve the string value.
 * @return A dynamically allocated copy of the string value, or NULL on error.
 */
static char * get_scalar_string_dup_or_null(struct yac_param * param) {

  size_t buflen = 32;
  char * value = xmalloc(buflen);

  while (1) {

    // Attempt to retrieve the scalar string value into the buffer.
    int ierr = yac_param_get_scalar(param, value, buflen);
    if (ierr == 0) return value;

    // Ensure that the error is due to insufficient buffer size,
    // not some other issue.
    YAC_ASSERT_F(
      strstr(yac_param_get_last_error(), "buffer") != NULL,
      "ERROR(get_scalar_string_dup_or_null): failed to get scalar string: %s",
      yac_param_get_last_error());

    // Prevent unbounded growth of the buffer size.
    YAC_ASSERT(
      buflen < (1u << 17),
      "ERROR(get_scalar_string_dup_or_null): buffer size exceeded limit");

    // Double the buffer size and try again.
    buflen *= 2;
    value = xrealloc(value, buflen);
  }
}

// Forward declaration of helper functions to get pack sizes for
// different parameter types.
static size_t get_param_record_pack_size(
  struct yac_param * param, MPI_Comm comm, char const * routine);

/**
 * @brief Get the size in bytes required to pack a scalar parameter record.
 */
static size_t get_scalar_record_pack_size(
  struct yac_param * param, MPI_Comm comm, char const * routine) {

  size_t pack_size = get_mpi_pack_size(1, MPI_INT, comm); // for parameter type

  // Get the scalar kind (int, double, string)
  // to determine how to packing size accordingly.
  enum yac_param_scalar_kind scalar_kind = YAC_PARAM_SCALAR_KIND_INVALID;
  int ierr = yac_param_get_scalar_kind(param, &scalar_kind);
  YAC_ASSERT_F(
    ierr == 0,
    "ERROR(%s): failed to get scalar kind: %s",
    routine, yac_param_get_last_error());

  switch (scalar_kind) {
    YAC_UNREACHABLE_DEFAULT_F(
      "ERROR(%s): unsupported scalar kind %d", routine, (int)scalar_kind);
    case (YAC_PARAM_SCALAR_KIND_INT):
      pack_size += get_mpi_pack_size(1, MPI_INT, comm);
      break;
    case (YAC_PARAM_SCALAR_KIND_DBLE):
      pack_size += get_mpi_pack_size(1, MPI_DOUBLE, comm);
      break;
    case (YAC_PARAM_SCALAR_KIND_STR): {
      char * value = get_scalar_string_dup_or_null(param);
      pack_size += yac_string_get_pack_size(routine, value, comm, 1);
      free(value);
      break;
    }
  }

  return pack_size;
}

/**
 * @brief Get the size in bytes required to pack a struct parameter record.
 */
static size_t get_struct_record_pack_size(
  struct yac_param * param, MPI_Comm comm, char const * routine) {

  // for number of non-default sub-parameters
  size_t pack_size = get_mpi_pack_size(1, YAC_MPI_SIZE_T, comm);

  // Get the number of sub-parameters in the struct.
  size_t sub_count = 0;
  int ierr = yac_param_get_sub_count(param, &sub_count);
  YAC_ASSERT_F(
    ierr == 0,
    "ERROR(%s): failed to get sub-parameter count of parameter \"%s\": %s",
    routine, yac_param_get_name(param), yac_param_get_last_error());

  // For each non-default sub-parameter, we need to account for its name and
  // its record size.
  for (size_t i = 0; i < sub_count; ++i) {

    // Get the sub-parameter at index i.
    struct yac_param * sub_param = NULL;
    ierr = yac_param_get_sub_by_index(param, i, &sub_param);
    YAC_ASSERT_F(
      ierr == 0,
      "ERROR(%s): failed to access sub-parameter at index %zu of parameter "
      "\"%s\": %s",
      routine, i, yac_param_get_name(param), yac_param_get_last_error());

    // Check if the sub-parameter is at its default state.
    int sub_is_default = yac_param_is_default(sub_param);
    YAC_ASSERT_F(
      sub_is_default >= 0,
      "ERROR(%s): failed to query default state of sub-parameter at index %zu "
      "of parameter \"%s\": %s",
      routine, i, yac_param_get_name(param), yac_param_get_last_error());

    // If the sub-parameter is not at its default state, we need to account for
    // its name and its record size in the total pack size.
    if (!sub_is_default) {

      // Get the name of the sub-parameter.
      char const * sub_name = yac_param_get_name(sub_param);
      YAC_ASSERT_F(
        sub_name != NULL,
        "ERROR(%s): encountered unnamed sub-parameter at index %zu of parameter "
        "\"%s\"",
        routine, i, yac_param_get_name(param));

      pack_size +=
        yac_string_get_pack_size(routine, sub_name, comm, 0) + // name
        get_param_record_pack_size(sub_param, comm, routine);  // record
    }
  }

  return pack_size;
}

/**
 * @brief Get the size in bytes required to pack a list parameter record.
 */
static size_t get_list_record_pack_size(
  struct yac_param * param, MPI_Comm comm, char const * routine) {

  size_t pack_size = get_mpi_pack_size(1, YAC_MPI_SIZE_T, comm); // for sub_count

  // Get the number of sub-parameters in the list.
  size_t sub_count = 0;
  int ierr = yac_param_get_sub_count(param, &sub_count);
  YAC_ASSERT_F(
    ierr == 0,
    "ERROR(%s): failed to get list size: %s",
    routine, yac_param_get_last_error());

  // For each element in the list, we need to account for its type and value.
  for (size_t i = 0; i < sub_count; ++i) {
    struct yac_param * sub_param = NULL;
    ierr = yac_param_get_sub_by_index(param, i, &sub_param);
    YAC_ASSERT_F(
      ierr == 0,
      "ERROR(%s): failed to access list element at index %zu: %s",
      routine, i, yac_param_get_last_error());
    pack_size +=
      get_param_record_pack_size(sub_param, comm, routine);  // record
  }

  return pack_size;
}

/**
 * @brief Get the size in bytes required to pack a parameter record.
 */
static size_t get_param_record_pack_size(
  struct yac_param * param, MPI_Comm comm, char const * routine) {

  size_t pack_size = get_mpi_pack_size(1, MPI_INT, comm); // for parameter type

  // Determine whether the parameter is at its default state.
  int is_default = yac_param_is_default(param);
  YAC_ASSERT_F(
    is_default >= 0,
    "ERROR(%s): failed to query default state of parameter \"%s\": %s",
    routine, yac_param_get_name(param), yac_param_get_last_error());

  // In case the parameter is at its default state,
  // we set its type to empty.
  enum yac_param_type type =
    is_default ? YAC_PARAM_TYPE_EMPTY : yac_param_get_type(param);

  // Determine the packing size of the parameter record based on its type.
  switch (type) {
    YAC_UNREACHABLE_DEFAULT_F(
      "ERROR(%s): unsupported parameter type %d",
      routine, (int)type);
    case (YAC_PARAM_TYPE_EMPTY):
      break;
    case (YAC_PARAM_TYPE_SCALAR):
      pack_size += get_scalar_record_pack_size(param, comm, routine);
      break;
    case (YAC_PARAM_TYPE_STRUCT):
      pack_size += get_struct_record_pack_size(param, comm, routine);
      break;
    case (YAC_PARAM_TYPE_LIST):
      pack_size += get_list_record_pack_size(param, comm, routine);
      break;
  }

  return pack_size;
}

/**
 * @brief Public function to get the size in bytes required to pack a parameter
 *        record.
 */
size_t yac_param_get_pack_size(
  struct yac_param * param, MPI_Comm comm, char const * routine) {

  YAC_ASSERT_F(param != NULL, "ERROR(%s): param is NULL", routine);

  return get_param_record_pack_size(param, comm, routine);
}

// Forward declaration of helper functions to pack different parameter types.
static void pack_param_record(
  struct yac_param * param, void * buffer, int buffer_size, int * position,
  MPI_Comm comm, char const * routine);

/**
 * @brief Pack a scalar parameter record into a buffer.
 */
static void pack_param_record_scalar(
  struct yac_param * param, void * buffer, int buffer_size,
  int * position, MPI_Comm comm, char const * routine) {

  // Determine the scalar kind (int, double, string) to know how to pack the
  // value.
  enum yac_param_scalar_kind scalar_kind = YAC_PARAM_SCALAR_KIND_INVALID;
  int ierr = yac_param_get_scalar_kind(param, &scalar_kind);
  YAC_ASSERT_F(
    ierr == 0,
    "ERROR(%s): failed to get scalar kind: %s",
    routine, yac_param_get_last_error());

  // Pack the scalar kind as an integer to indicate the type of scalar.
  int scalar_kind_int = (int)scalar_kind;
  yac_mpi_call(
    MPI_Pack(
      &scalar_kind_int, 1, MPI_INT,
      buffer, buffer_size, position, comm), comm);

  switch (scalar_kind) {

    YAC_UNREACHABLE_DEFAULT_F(
      "ERROR(%s): unsupported scalar kind %d of parameter \"%s\"",
      routine, (int)scalar_kind, yac_param_get_name(param));

    case (YAC_PARAM_SCALAR_KIND_INT): {
      int value = INT_MAX;
      int ierr = yac_param_get_scalar_int(param, &value);
      YAC_ASSERT_F(
        ierr == 0,
        "ERROR(%s): failed to read scalar int value of parameter \"%s\": %s",
        routine, yac_param_get_name(param), yac_param_get_last_error());
      yac_mpi_call(
        MPI_Pack(&value, 1, MPI_INT, buffer, buffer_size, position, comm),
        comm);
      break;
    }

    case (YAC_PARAM_SCALAR_KIND_DBLE): {
      double value = NAN;
      int ierr = yac_param_get_scalar_dble(param, &value);
      YAC_ASSERT_F(
        ierr == 0,
        "ERROR(%s): failed to read scalar double value of parameter \"%s\": %s",
        routine, yac_param_get_name(param), yac_param_get_last_error());
      yac_mpi_call(
        MPI_Pack(&value, 1, MPI_DOUBLE, buffer, buffer_size, position, comm),
        comm);
      break;
    }

    case (YAC_PARAM_SCALAR_KIND_STR): {
      char * value = get_scalar_string_dup_or_null(param);
      yac_string_pack(
        routine, value, buffer, buffer_size, position, comm, 1);
      free(value);
      break;
    }
  }
}

/**
 * @brief Pack a struct parameter record into a buffer.
 */
static void pack_param_record_struct(
  struct yac_param * param, void * buffer, int buffer_size,
  int * position, MPI_Comm comm, char const * routine) {

  // Get the number of sub-parameters in the struct.
  size_t sub_count = 0;
  int ierr = yac_param_get_sub_count(param, &sub_count);
  YAC_ASSERT_F(
    ierr == 0,
    "ERROR(%s): failed to get sub-parameter count: %s",
    routine, yac_param_get_last_error());

  // Determine number of non-default sub-parameters to pack.
  size_t num_custom_subs = 0;
  for (size_t i = 0; i < sub_count; ++i) {

    // Get the sub-parameter at index i.
    struct yac_param * sub_param = NULL;
    ierr = yac_param_get_sub_by_index(param, i, &sub_param);
    YAC_ASSERT_F(
      ierr == 0,
      "ERROR(%s): failed to access sub-parameter at index %zu of parameter "
      "\"%s\": %s", routine, i, yac_param_get_name(param),
      yac_param_get_last_error());

    // Check if the sub-parameter is at its default state.
    int sub_is_default = yac_param_is_default(sub_param);
    YAC_ASSERT_F(
      sub_is_default >= 0,
      "ERROR(%s): failed to query sub-parameter default state of parameter "
      "\"%s\": %s",
      routine, yac_param_get_name(param), yac_param_get_last_error());
    if (!sub_is_default) ++num_custom_subs;
  }

  yac_mpi_call(
    MPI_Pack(
      &num_custom_subs, 1, YAC_MPI_SIZE_T,
      buffer, buffer_size, position, comm), comm);

  // Pack each non-default sub-parameter into the buffer.
  for (size_t i = 0; i < sub_count; ++i) {

    // Get the sub-parameter at index i.
    struct yac_param * sub_param = NULL;
    ierr = yac_param_get_sub_by_index(param, i, &sub_param);
    YAC_ASSERT_F(
      ierr == 0,
      "ERROR(%s): failed to access sub-parameter at index %zu of parameter "
      "\"%s\": %s",
      routine, i, yac_param_get_name(param), yac_param_get_last_error());

    // Check if the sub-parameter is at its default state.
    int sub_is_default = yac_param_is_default(sub_param);
    YAC_ASSERT_F(
      sub_is_default >= 0,
      "ERROR(%s): failed to query sub-parameter default state of parameter "
      "\"%s\": %s",
      routine, yac_param_get_name(param), yac_param_get_last_error());

    // If the sub-parameter is not at its default state,
    // pack its name and record.
    if (!sub_is_default) {

      // Pack the sub-parameter name into the buffer.
      char const * sub_name = yac_param_get_name(sub_param);
      YAC_ASSERT_F(
        sub_name != NULL,
        "ERROR(%s): encountered unnamed sub-parameter",
        routine);
      yac_string_pack(
        routine, sub_name, buffer, buffer_size, position, comm, 0);

      // Pack the sub-parameter record into the buffer.
      pack_param_record(
        sub_param, buffer, buffer_size, position, comm, routine);
    }
  }
}

/**
 * @brief Pack a list parameter record into a buffer.
 */
static void pack_param_record_list(
  struct yac_param * param, void * buffer, int buffer_size,
  int * position, MPI_Comm comm, char const * routine) {

  // Get the number of sub-parameters (elements) in the list.
  size_t sub_count = 0;
  int ierr = yac_param_get_sub_count(param, &sub_count);
  YAC_ASSERT_F(
    ierr == 0,
    "ERROR(%s): failed to get list size: %s",
    routine, yac_param_get_last_error());

  // Pack number of elements into the buffer.
  yac_mpi_call(
    MPI_Pack(
      &sub_count, 1, YAC_MPI_SIZE_T,
      buffer, buffer_size, position, comm), comm);

  for (size_t i = 0; i < sub_count; ++i) {

    // Get the sub-parameter (element) at index i.
    struct yac_param * sub_param = NULL;
    ierr = yac_param_get_sub_by_index(param, i, &sub_param);
    YAC_ASSERT_F(
      ierr == 0,
      "ERROR(%s): failed to access list element at index %zu of parameter "
      "\"%s\": %s", routine, i, yac_param_get_name(param),
      yac_param_get_last_error());

    // Pack the sub-parameter record into the buffer.
    pack_param_record(sub_param, buffer, buffer_size, position, comm, routine);
  }
}

/**
 * @brief Pack a parameter record into a buffer.
 */
static void pack_param_record(
  struct yac_param * param, void * buffer, int buffer_size,
  int * position, MPI_Comm comm, char const * routine) {

  // Determine whether the parameter is at its default state.
  int is_default = yac_param_is_default(param);
  YAC_ASSERT_F(
    is_default >= 0,
    "ERROR(%s): failed to query default state of parameter \"%s\": %s",
    routine, yac_param_get_name(param), yac_param_get_last_error());

  // In case the parameter is at its default state,
  // we set its type to empty.
  enum yac_param_type type =
    is_default ? YAC_PARAM_TYPE_EMPTY : yac_param_get_type(param);
  int type_int = (int)type;

  yac_mpi_call(
    MPI_Pack(
      &type_int, 1, MPI_INT, buffer, buffer_size, position, comm), comm);

  // Pack the record based on its type.
  switch (type) {
    YAC_UNREACHABLE_DEFAULT_F(
      "ERROR(%s): unsupported parameter type %d of parameter \"%s\"",
      routine, type_int, yac_param_get_name(param));
    case (YAC_PARAM_TYPE_EMPTY):
      break;
    case (YAC_PARAM_TYPE_SCALAR):
      pack_param_record_scalar(
        param, buffer, buffer_size, position, comm, routine);
      break;
    case (YAC_PARAM_TYPE_STRUCT):
      pack_param_record_struct(
        param, buffer, buffer_size, position, comm, routine);
      break;
    case (YAC_PARAM_TYPE_LIST):
      pack_param_record_list(
        param, buffer, buffer_size, position, comm, routine);
      break;
  }
}

/**
 * @brief Public function to pack a parameter record into a buffer.
 */
void yac_param_pack(
  struct yac_param * param, void * buffer, int buffer_size,
  int * position, MPI_Comm comm, char const * routine) {

  YAC_ASSERT_F(param != NULL, "ERROR(%s): param is NULL", routine);

  pack_param_record(param, buffer, buffer_size, position, comm, routine);
}

// Forward declaration of helper functions to unpack and apply different
// parameter types.
static void unpack_and_apply_param_record(
  struct yac_param * param, void const * buffer, int buffer_size,
  int * position, MPI_Comm comm, char const * routine);

static void unpack_and_apply_param_record_scalar(
  struct yac_param * param, void const * buffer, int buffer_size,
  int * position, MPI_Comm comm, char const * routine) {

  // Unpack the scalar kind from the buffer to determine how to interpret
  // the value.
  int packed_kind_int = (int)YAC_PARAM_SCALAR_KIND_INVALID;
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position,
      &packed_kind_int, 1, MPI_INT, comm), comm);
  enum yac_param_scalar_kind packed_kind =
    (enum yac_param_scalar_kind)packed_kind_int;

  // Get the actual scalar kind of the target parameter and ensure it matches
  // the packed kind.
  enum yac_param_scalar_kind actual_kind = YAC_PARAM_SCALAR_KIND_INVALID;
  int ierr = yac_param_get_scalar_kind(param, &actual_kind);
  YAC_ASSERT_F(
    ierr == 0, "ERROR(%s): failed to get scalar kind: %s",
    routine, yac_param_get_last_error());
  YAC_ASSERT_F(
    packed_kind == actual_kind,
    "ERROR(%s): packed scalar kind %d does not match target kind %d",
    routine, packed_kind_int, (int)actual_kind);

  // Unpack and set the scalar value based on its kind.
  switch (packed_kind) {

    YAC_UNREACHABLE_DEFAULT_F(
      "ERROR(%s): unsupported packed scalar kind %d", routine, packed_kind_int);

    case (YAC_PARAM_SCALAR_KIND_INT): {
      int value = INT_MAX;
      yac_mpi_call(
        MPI_Unpack(buffer, buffer_size, position,
          &value, 1, MPI_INT, comm), comm);
      ierr = yac_param_set_scalar_int(param, value);
      YAC_ASSERT_F(
        ierr == 0,
        "ERROR(%s): failed to set integer scalar: %s",
        routine, yac_param_get_last_error());
      break;
    }

    case (YAC_PARAM_SCALAR_KIND_DBLE): {
      double value = NAN;
      yac_mpi_call(
        MPI_Unpack(
          buffer, buffer_size, position,
          &value, 1, MPI_DOUBLE, comm), comm);
      ierr = yac_param_set_scalar_dble(param, value);
      YAC_ASSERT_F(
        ierr == 0,
        "ERROR(%s): failed to set double scalar: %s",
        routine, yac_param_get_last_error());
      break;
    }

    case (YAC_PARAM_SCALAR_KIND_STR): {
      char * value = yac_string_unpack(buffer, buffer_size, position, comm);
      ierr = yac_param_set_scalar(param, value);
      YAC_ASSERT_F(
        ierr == 0,
        "ERROR(%s): failed to set string scalar: %s",
        routine, yac_param_get_last_error());
      free(value);
      break;
    }
  }
}

/**
 * @brief Unpack a struct parameter record from a buffer and apply it to the
 *        given parameter.
 */
static void unpack_and_apply_param_record_struct(
  struct yac_param * param, void const * buffer, int buffer_size,
  int * position, MPI_Comm comm, char const * routine) {

  // Unpack the number of non-default children in the struct parameter.
  size_t num_custom_subs = 0;
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position,
      &num_custom_subs, 1, YAC_MPI_SIZE_T, comm), comm);

  // For each child, unpack its name and apply the corresponding parameter
  // record.
  for (size_t i = 0; i < num_custom_subs; ++i) {

    // Unpack the name of the child parameter from the buffer.
    char * child_name = yac_string_unpack(buffer, buffer_size, position, comm);
    YAC_ASSERT_F(
      child_name != NULL,
      "ERROR(%s): failed to unpack struct child name for parameter \"%s\"",
      routine, yac_param_get_name(param));

    // Get the sub-parameter corresponding to the unpacked child name.
    struct yac_param * sub_param = NULL;
    int ierr = yac_param_get_sub_by_name(param, child_name, &sub_param);
    YAC_ASSERT_F(
      ierr == 0,
      "ERROR(%s): failed to access struct child \"%s\" for parameter \"%s\": %s",
      routine, child_name, yac_param_get_name(param),
      yac_param_get_last_error());

    // Unpack and apply the parameter record for the child parameter.
    unpack_and_apply_param_record(
      sub_param, buffer, buffer_size, position, comm, routine);

    free(child_name);
  }
}

static void unpack_and_apply_param_record_list(
  struct yac_param * param, void const * buffer, int buffer_size,
  int * position, MPI_Comm comm, char const * routine) {

  // Unpack the number of elements in the list parameter from the buffer.
  size_t sub_count = 0;
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position,
      &sub_count, 1, YAC_MPI_SIZE_T, comm), comm);

  // Unpack and apply each element in the list parameter.
  for (size_t i = 0; i < sub_count; ++i) {

    // Append a new entry to the list
    struct yac_param * sub_param = NULL;
    int ierr = yac_param_append(param, &sub_param);
    YAC_ASSERT_F(
      ierr == 0,
      "ERROR(%s): failed to append list element for parameter \"%s\": %s",
      routine, yac_param_get_name(param), yac_param_get_last_error());

    // Unpack and apply entry
    unpack_and_apply_param_record(
      sub_param, buffer, buffer_size, position, comm, routine);
  }
}

/**
 * @brief Unpack a parameter record from a buffer and apply it to the given
 *        parameter, including its type, default state, and value.
 */
static void unpack_and_apply_param_record(
  struct yac_param * param, void const * buffer, int buffer_size,
  int * position, MPI_Comm comm, char const * routine) {

  // Unpack the parameter type from the buffer.
  int packed_type_int = (int)YAC_PARAM_TYPE_INVALID;
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position,
      &packed_type_int, 1, MPI_INT, comm), comm);

  enum yac_param_type packed_type = (enum yac_param_type)packed_type_int;

  // If the packed type is empty, there is nothing to apply, so we return early.
  if (packed_type == YAC_PARAM_TYPE_EMPTY) return;

  // Get the actual type of the target parameter and ensure it matches the
  // packed type.
  enum yac_param_type actual_type = yac_param_get_type(param);
  YAC_ASSERT_F(
    packed_type == actual_type,
    "ERROR(%s): packed type %d does not match target type %d",
    routine, packed_type_int, (int)actual_type);

  switch (packed_type) {

    YAC_UNREACHABLE_DEFAULT_F(
      "ERROR(%s): unsupported packed parameter type %d",
      routine, packed_type_int);

    case (YAC_PARAM_TYPE_SCALAR): {

      unpack_and_apply_param_record_scalar(
        param, buffer, buffer_size, position, comm, routine);
      break;
    }

    case (YAC_PARAM_TYPE_STRUCT): {

      unpack_and_apply_param_record_struct(
        param, buffer, buffer_size, position, comm, routine);
      break;
    }

    case (YAC_PARAM_TYPE_LIST): {

      unpack_and_apply_param_record_list(
        param, buffer, buffer_size, position, comm, routine);
      break;
    }
  }
}

void yac_param_unpack(
  struct yac_param * param,
  void const * buffer,
  int buffer_size,
  int * position,
  MPI_Comm comm,
  char const * routine) {

  YAC_ASSERT_F(param != NULL, "ERROR(%s): param is NULL", routine);

  unpack_and_apply_param_record(param, buffer, buffer_size, position, comm,
    routine);
}