// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <math.h>
#include <string.h>
#include <limits.h>

#include "geometry.h"
#include "yac_mpi_internal.h"
#include "interpolation/interp_stack_config.h"

union yac_interp_stack_config_entry {
  struct {
    enum yac_interpolation_list type;
  } general;
  struct {
    enum yac_interpolation_list type;
    enum yac_interp_avg_weight_type reduction_type;
    int partial_coverage;
  } average;
  struct {
    enum yac_interpolation_list type;
    struct yac_interp_method_nnn_config config;
  } n_nearest_neighbor,
    radial_basis_function;
  struct {
    enum yac_interpolation_list type;
    int order;
    int enforced_conserv;
    int partial_coverage;
    enum yac_interp_method_conserv_normalisation normalisation;
  } conservative;
  struct {
    enum yac_interpolation_list type;
    struct yac_interp_spmap_config * default_config;
    struct yac_spmap_overwrite_config ** overwrite_configs;
  } spmap;
  struct {
    enum yac_interpolation_list type;
  } hcsbb;
  struct {
    enum yac_interpolation_list type;
    char filename[YAC_MAX_FILE_NAME_LENGTH];
    enum yac_interp_file_on_missing_file on_missing_file;
    enum yac_interp_file_on_success on_success;
  } user_file;
  struct {
    enum yac_interpolation_list type;
    double value;
  } fixed;
  struct {
    enum yac_interpolation_list type;
    char constructor_key[YAC_MAX_ROUTINE_NAME_LENGTH];
    char do_search_key[YAC_MAX_ROUTINE_NAME_LENGTH];
  } check;
  struct {
    enum yac_interpolation_list type;
    int creep_distance;
  } creep;
  struct {
    enum yac_interpolation_list type;
    char func_compute_weights_key[YAC_MAX_ROUTINE_NAME_LENGTH];
  } user_callback;
  struct {
    enum yac_interpolation_list type;
    enum yac_interp_ncc_weight_type weight_type;
    int partial_coverage;
  } nearest_corner_cells;
  struct {
    enum yac_interpolation_list type;
    struct yac_interp_method_dnn_config config;
  } distance_nearest_neighbor;
};

struct yac_interp_stack_config {
  union yac_interp_stack_config_entry * config;
  size_t size;
};

static void yac_interp_stack_config_entry_copy(
  union yac_interp_stack_config_entry * to,
  union yac_interp_stack_config_entry * from) {

  *to = *from;

  if (to->general.type == YAC_SOURCE_TO_TARGET_MAP) {

    to->spmap.default_config =
      yac_interp_spmap_config_copy(from->spmap.default_config);
    to->spmap.overwrite_configs =
      yac_spmap_overwrite_configs_copy(
        (struct yac_spmap_overwrite_config const * const *)
          from->spmap.overwrite_configs);
  }
}

struct yac_interp_stack_config * yac_interp_stack_config_copy(
  struct yac_interp_stack_config * interp_stack) {

  struct yac_interp_stack_config * interp_stack_copy =
    xmalloc(1 * sizeof(*interp_stack_copy));
  interp_stack_copy->size = interp_stack->size;
  interp_stack_copy->config =
    xmalloc(interp_stack_copy->size * sizeof(*(interp_stack_copy->config)));
  for (size_t i = 0; i < interp_stack_copy->size; ++i)
    yac_interp_stack_config_entry_copy(
      interp_stack_copy->config + i, interp_stack->config + i);
  return interp_stack_copy;
}

// Comparison helper macros
#define CHECK_BASIC(FIELD) \
  if ((a->FIELD) != (b->FIELD)) \
    return ((a->FIELD) > (b->FIELD)) - ((a->FIELD) < (b->FIELD))

#define CHECK_INT CHECK_BASIC
#define CHECK_DOUBLE CHECK_BASIC
#define CHECK_ENUM CHECK_BASIC

#define CHECK_ANGLE(FIELD) \
  if (fabs((a->FIELD) - (b->FIELD)) > yac_angle_tol) \
    return ((a->FIELD) > (b->FIELD)) - ((a->FIELD) < (b->FIELD))

#define RETURN_ON_DIFFERENT(expr) \
  do { int ret; if ((ret = (expr))) return ret; } while(0)

// Use memcmp for correct handling of NaNs in fixed values
#define CHECK_DOUBLE_NAN(FIELD) \
  RETURN_ON_DIFFERENT(memcmp(&(a->FIELD), &(b->FIELD), sizeof(a->FIELD)))

#define CHECK_STRING(FIELD) \
  RETURN_ON_DIFFERENT(strncmp(a->FIELD, b->FIELD, sizeof(a->FIELD)))

#define CHECK_STRUCT(PTR_FIELD, CMP_ROUTINE) \
  RETURN_ON_DIFFERENT(CMP_ROUTINE(a->PTR_FIELD, b->PTR_FIELD))

#define CHECK_NULL_POINTER(FIELD) \
  RETURN_ON_DIFFERENT((a->FIELD == NULL) - (b->FIELD == NULL))

/**
 * \brief Compares two interpolation stack configuration entries
 *
 * This function implements a total ordering comparison for interpolation
 * stack configuration entries.
 *
 * The comparison is performed hierarchically:
 * 1. First by interpolation type (enum yac_interpolation_list)
 * 2. Then by type-specific configuration parameters
 *
 * For floating-point comparisons, yac_angle_tol is used as the tolerance
 * threshold. For NaN values in fixed value interpolations, memcmp is used
 * to ensure correct handling.
 *
 * \param[in] a_ pointer to first interpolation stack config entry
 * \param[in] b_ pointer to second interpolation stack config entry
 *
 * \return -1 if a < b, 0 if a == b, 1 if a > b (standard comparator convention)
 *
 * \remark Both entries must have defined interpolation types (not YAC_UNDEFINED)
 * \remark This function can be used with qsort and other comparison-based
 *         algorithms
 */
static int yac_interp_stack_config_entry_compare(
  void const * a_, void const * b_) {

  union yac_interp_stack_config_entry const * a =
   (union yac_interp_stack_config_entry const *)a_;
  union yac_interp_stack_config_entry const * b =
   (union yac_interp_stack_config_entry const *)b_;

  // Ensure both entries have a defined interpolation type
  YAC_ASSERT(
    (a->general.type != YAC_UNDEFINED) && (b->general.type != YAC_UNDEFINED),
    "ERROR(yac_interp_stack_config_entry_compare): "
    "interpolation type is undefined");

  // First compare by interpolation type
  CHECK_ENUM(general.type);

  switch(a->general.type) {
    YAC_UNREACHABLE_DEFAULT(
      "ERROR(yac_interp_stack_config_entry_compare): "
      "invalid interpolation type");
    case (YAC_BERNSTEIN_BEZIER):
      // No parameters to compare for this method
      break;
    case (YAC_AVERAGE): {
      // Compare reduction type first
      CHECK_ENUM(average.reduction_type);
      // Then compare partial_coverage flag
      CHECK_INT(average.partial_coverage);
      break;
    }
    case (YAC_RADIAL_BASIS_FUNCTION):
    case (YAC_N_NEAREST_NEIGHBOR): {
      // Compare number of neighbors
      CHECK_INT(n_nearest_neighbor.config.n);
      // Compare max_search_distance with tolerance
      CHECK_ANGLE(n_nearest_neighbor.config.max_search_distance);
      // Compare weighting type
      CHECK_ENUM(n_nearest_neighbor.config.type);
      // Compare type-specific scale parameter
      switch (a->n_nearest_neighbor.config.type) {
        YAC_UNREACHABLE_DEFAULT(
          "ERROR(yac_interp_stack_config_entry_compare): "
          "invalid n-nearest-neighbour weight type");
        case (YAC_INTERP_NNN_GAUSS):
          CHECK_DOUBLE(n_nearest_neighbor.config.data.gauss_scale);
          break;
        case (YAC_INTERP_NNN_RBF):
          CHECK_DOUBLE(n_nearest_neighbor.config.data.rbf_scale);
          break;
        case (YAC_INTERP_NNN_AVG):
        case (YAC_INTERP_NNN_DIST):
        case (YAC_INTERP_NNN_ZERO):
          // For other types, no further parameter to compare
          break;
      };
      break;
    }
    case (YAC_CONSERVATIVE): {
      // Compare conservative interpolation parameters in order of significance
      // 1. Order of the conservative method (1=first order, 2=second order)
      CHECK_INT(conservative.order);

      // 2. Enforced conservation flag (0=off, 1=on)
      //    If true, weights are scaled to sum to 1.0 (only for first order)
      CHECK_INT(conservative.enforced_conserv);

      // 3. Partial coverage flag (0=off, 1=on)
      //    If false, target cells not fully covered by source cells are
      //    not interpolated
      CHECK_INT(conservative.partial_coverage);

      // 4. Area normalisation method (destarea, fracarea, ...)
      //    See SCRIP documentation for details
      CHECK_ENUM(conservative.normalisation);
      break;
    }
    case (YAC_SOURCE_TO_TARGET_MAP): {
      // 1. Compare the default configuration for source-to-target mapping
      CHECK_STRUCT(spmap.default_config, yac_interp_spmap_config_compare);

      // 2. Compare presence/absence of overwrite config lists
      //    (NULL means no overwrites defined)
      CHECK_NULL_POINTER(spmap.overwrite_configs);

      // 3. If overwrite configs exist, compare each entry in order
      if (a->spmap.overwrite_configs != NULL) {
        for (size_t i = 0;
            (a->spmap.overwrite_configs[i] != NULL) ||
            (b->spmap.overwrite_configs[i] != NULL); ++i) {
          // Compare presence/absence of each overwrite config
          CHECK_NULL_POINTER(spmap.overwrite_configs[i]);
          // Compare the actual overwrite config content
          CHECK_STRUCT(spmap.overwrite_configs[i],
                       yac_spmap_overwrite_config_compare);
        }
      }
      break;
    }
    case (YAC_FIXED_VALUE): {
      // Use memcmp for correct handling of NaNs in fixed values
      CHECK_DOUBLE_NAN(fixed.value);
      break;
    }
    case (YAC_USER_FILE): {
      // Compare user file interpolation options:
      // 1. on_missing_file: behavior if file is missing (error/continue)
      CHECK_ENUM(user_file.on_missing_file);
      // 2. on_success: behavior if file is successfully read (stop/continue)
      CHECK_ENUM(user_file.on_success);
      // 3. filename: path to the weight file (lexical comparison)
      CHECK_STRING(user_file.filename);
      break;
    }
    case (YAC_CHECK): {
      // Compare check method configuration:
      // 1. constructor_key: identifies the constructor callback
      CHECK_STRING(check.constructor_key);
      // 2. do_search_key: identifies the do_search callback
      CHECK_STRING(check.do_search_key);
      break;
    };
    case (YAC_CREEP): {
      // Compare creep fill interpolation parameter:
      // creep_distance: number of iterations for extrapolation
      CHECK_INT(creep.creep_distance);
      break;
    }
    case (YAC_USER_CALLBACK): {
      // Compare user callback interpolation:
      // func_compute_weights_key: string key for user weight callback
      CHECK_STRING(user_callback.func_compute_weights_key);
      break;
    }
    case (YAC_NEAREST_CORNER_CELLS): {
      // Compare nearest corner cells interpolation options:
      // 1. weight_type: averaging/weighting method
      CHECK_ENUM(nearest_corner_cells.weight_type);
      // 2. partial_coverage: allow partial source cell coverage
      CHECK_INT(nearest_corner_cells.partial_coverage);
      break;
    }
    case (YAC_DISTANCE_NEAREST_NEIGHBOR): {
      // Compare distance-based nearest neighbor interpolation options:
      // 1. Weighting type (AVG, DIST, GAUSS, RBF, ...)
      CHECK_ENUM(distance_nearest_neighbor.config.type);
      // 2. Search distance type (fixed or cell-area scaled)
      CHECK_ENUM(distance_nearest_neighbor.config.search_distance_type);
      // 3. Compare search distance value (fixed or scale, with tolerance)
      switch (a->distance_nearest_neighbor.config.search_distance_type) {
        YAC_UNREACHABLE_DEFAULT(
          "ERROR(yac_interp_stack_config_entry_compare): "
          "invalid distance-nearest-neighbour search distance type");
        case (YAC_INTERP_DNN_SEARCH_DISTANCE_FIXED): {
          CHECK_ANGLE(distance_nearest_neighbor.config.search_distance.fixed);
          break;
        }
        case (YAC_INTERP_DNN_SEARCH_DISTANCE_CELL_AREA): {
          CHECK_ANGLE(distance_nearest_neighbor.config.search_distance.scale);
          break;
        }
      }
      // 4. Compare scale parameter for GAUSS/RBF types
      switch (a->distance_nearest_neighbor.config.type) {
        YAC_UNREACHABLE_DEFAULT(
          "ERROR(yac_interp_stack_config_entry_compare): "
          "invalid distance-nearest-neighbour search distance type");
        case (YAC_INTERP_DNN_WEIGHT_GAUSS):
          CHECK_DOUBLE(distance_nearest_neighbor.config.scale.gauss);
          break;
        case (YAC_INTERP_DNN_WEIGHT_RBF):
          CHECK_DOUBLE(distance_nearest_neighbor.config.scale.rbf);
          break;
        case (YAC_INTERP_DNN_WEIGHT_AVG): {__attribute__((fallthrough));}
        case (YAC_INTERP_DNN_WEIGHT_DIST):
          // nothing to compare
          break;
      };
      break;
    }
  }; // switch interpolation type

  // no difference between interpolation stack entries was found
  return 0;
}

#undef CHECK_BASIC
#undef CHECK_INT
#undef CHECK_DOUBLE
#undef CHECK_ENUM
#undef CHECK_ANGLE
#undef RETURN_ON_DIFFERENT
#undef CHECK_DOUBLE_NAN
#undef CHECK_STRING
#undef CHECK_STRUCT
#undef CHECK_NULL_POINTER

int yac_interp_stack_config_compare(void const * a_, void const * b_) {

  struct yac_interp_stack_config const * a =
   (struct yac_interp_stack_config const *)a_;
  struct yac_interp_stack_config const * b =
   (struct yac_interp_stack_config const *)b_;

  int ret;
  if ((ret = (a->size > b->size) - (a->size < b->size))) return ret;

  size_t stack_size = a->size;
  for (size_t method_idx = 0; method_idx < stack_size; ++method_idx)
    if ((ret =
           yac_interp_stack_config_entry_compare(
             &(a->config[method_idx]), &(b->config[method_idx]))))
      return ret;
  return 0;
}

struct interp_method ** yac_interp_stack_config_generate(
  struct yac_interp_stack_config * interp_stack) {

  size_t interp_stack_size = interp_stack->size;
  struct interp_method ** method_stack =
    xmalloc((interp_stack_size + 1) * sizeof(*method_stack));
  method_stack[interp_stack_size] = NULL;

  for (size_t i = 0; i < interp_stack_size; ++i) {

    YAC_ASSERT(
      interp_stack->config[i].general.type != YAC_UNDEFINED,
      "ERROR(yac_interp_stack_config_generate): "
      "unsupported interpolation method")
    switch((int)(interp_stack->config[i].general.type)) {
      YAC_UNREACHABLE_DEFAULT(
        "ERROR(yac_interp_stack_config_generate): "
        "invalid interpolation type");
      case(YAC_AVERAGE): {
        enum yac_interp_avg_weight_type weight_type =
          interp_stack->config[i].average.reduction_type;
        int partial_coverage =
          (int)interp_stack->config[i].average.partial_coverage;
        method_stack[i] =
          yac_interp_method_avg_new(weight_type, partial_coverage);
        break;
      }
      case(YAC_CONSERVATIVE): {
        int order =
          interp_stack->config[i].conservative.order;
        int enforced_conserv =
          interp_stack->config[i].conservative.enforced_conserv;
        int partial_coverage =
          interp_stack->config[i].conservative.partial_coverage;
        enum yac_interp_method_conserv_normalisation normalisation =
          interp_stack->config[i].conservative.normalisation;

        method_stack[i] =
          yac_interp_method_conserv_new(
            order, enforced_conserv, partial_coverage, normalisation);
        break;
      }
      case(YAC_FIXED_VALUE): {
        double fixed_value =
          interp_stack->config[i].fixed.value;
        method_stack[i] = yac_interp_method_fixed_new(fixed_value);
        break;
      }
      case(YAC_USER_FILE): {
        char const * weight_file_name =
          interp_stack->config[i].user_file.filename;
        enum yac_interp_file_on_missing_file on_missing_file =
          interp_stack->config[i].user_file.on_missing_file;
        enum yac_interp_file_on_success on_success =
          interp_stack->config[i].user_file.on_success;
        method_stack[i] =
          yac_interp_method_file_new(
            weight_file_name, on_missing_file, on_success);
        break;
      }
      case(YAC_CHECK): {
        func_constructor constructor_callback;
        void * constructor_user_data;
        func_do_search do_search_callback;
        void * do_search_user_data;

        yac_interp_method_check_get_constructor_callback(
          interp_stack->config[i].check.constructor_key,
          &constructor_callback, &constructor_user_data);
        yac_interp_method_check_get_do_search_callback(
          interp_stack->config[i].check.do_search_key,
          &do_search_callback, &do_search_user_data);

        method_stack[i] =
          yac_interp_method_check_new(
            constructor_callback, constructor_user_data,
            do_search_callback, do_search_user_data);
        break;
      }
      case (YAC_N_NEAREST_NEIGHBOR): {
        method_stack[i] =
          yac_interp_method_nnn_new(
            interp_stack->config[i].
              n_nearest_neighbor.config);
        break;
      }
      case (YAC_BERNSTEIN_BEZIER): {
        method_stack[i] =
          yac_interp_method_hcsbb_new();
        break;
      }
      case (YAC_RADIAL_BASIS_FUNCTION): {
        method_stack[i] =
          yac_interp_method_nnn_new(
            interp_stack->config[i].
              radial_basis_function.config);
        break;
      }
      case (YAC_SOURCE_TO_TARGET_MAP): {
        method_stack[i] =
          yac_interp_method_spmap_new(
            interp_stack->config[i].spmap.default_config,
            (struct yac_spmap_overwrite_config const * const *)
              interp_stack->config[i].spmap.overwrite_configs);
        break;
      }
      case (YAC_CREEP): {
        method_stack[i] =
          yac_interp_method_creep_new(
            interp_stack->config[i].creep.creep_distance);
        break;
      }
      case(YAC_USER_CALLBACK): {
        yac_func_compute_weights compute_weights_callback;
        void * user_data;
        yac_interp_method_callback_get_compute_weights_callback(
          interp_stack->config[i].user_callback.func_compute_weights_key,
          &compute_weights_callback, &user_data);

        method_stack[i] =
          yac_interp_method_callback_new(compute_weights_callback, user_data);
        break;
      }
      case(YAC_NEAREST_CORNER_CELLS): {
        method_stack[i] =
          yac_interp_method_ncc_new(
            interp_stack->config[i].nearest_corner_cells.weight_type,
            interp_stack->config[i].nearest_corner_cells.partial_coverage);
        break;
      }
      case(YAC_DISTANCE_NEAREST_NEIGHBOR): {
        method_stack[i] =
          yac_interp_method_dnn_new(
            interp_stack->config[i].distance_nearest_neighbor.config);
        break;
      }
    };
  }

  return method_stack;
}

static size_t yac_interp_stack_config_get_entry_pack_size(
  union yac_interp_stack_config_entry * entry, MPI_Comm comm) {

  int int_pack_size, dbl_pack_size;
  yac_mpi_call(MPI_Pack_size(1, MPI_INT, comm, &int_pack_size), comm);
  yac_mpi_call(MPI_Pack_size(1, MPI_DOUBLE, comm, &dbl_pack_size), comm);

  size_t pack_size = 0;

  YAC_ASSERT(
    entry->general.type != YAC_UNDEFINED,
    "ERROR(yac_interp_stack_config_get_entry_pack_size): "
    "invalid interpolation type")
  switch (entry->general.type) {
    YAC_UNREACHABLE_DEFAULT(
      "ERROR(yac_interp_stack_config_get_entry_pack_size): "
      "invalid interpolation type");
    case (YAC_AVERAGE):
      pack_size = (size_t)int_pack_size + // type
                  (size_t)int_pack_size + // reduction_type
                  (size_t)int_pack_size;  // partial_coverage
      break;
    case (YAC_RADIAL_BASIS_FUNCTION):
    case (YAC_N_NEAREST_NEIGHBOR):
      pack_size = (size_t)int_pack_size + // type
                  (size_t)int_pack_size + // weight_type
                  (size_t)int_pack_size + // n
                  (size_t)dbl_pack_size + // max_search_distance
                  (size_t)dbl_pack_size;  // scale
      break;
    case (YAC_CONSERVATIVE):
      pack_size = (size_t)int_pack_size + // type
                  (size_t)int_pack_size + // order
                  (size_t)int_pack_size + // enforced_conserv
                  (size_t)int_pack_size + // partial_coverage
                  (size_t)int_pack_size;  // normalisation
      break;
    case (YAC_SOURCE_TO_TARGET_MAP):
      pack_size = (size_t)int_pack_size + // type
                  yac_interp_spmap_config_get_pack_size(
                    entry->spmap.default_config, comm) +
                  yac_spmap_overwrite_configs_get_pack_size(
                    (struct yac_spmap_overwrite_config const * const *)
                      entry->spmap.overwrite_configs, comm);
      break;
    case (YAC_FIXED_VALUE):
      pack_size = (size_t)int_pack_size + // type
                  (size_t)dbl_pack_size;  // value
      break;
    case (YAC_BERNSTEIN_BEZIER):
      pack_size = (size_t)int_pack_size;  // type
      break;
    case (YAC_USER_FILE):
      pack_size = (size_t)int_pack_size + // type
                  (size_t)int_pack_size + // on_missing_file
                  (size_t)int_pack_size + // on_success
                  yac_string_get_pack_size(
                    "yac_interp_stack_config_get_entry_pack_size",
                    entry->user_file.filename, comm, 0);
      break;
    case (YAC_CHECK):
      pack_size = (size_t)int_pack_size + // type
                  yac_string_get_pack_size(
                    "yac_interp_stack_config_get_entry_pack_size",
                    entry->check.constructor_key, comm, 0) + // constructor_key
                  yac_string_get_pack_size(
                    "yac_interp_stack_config_get_entry_pack_size",
                    entry->check.do_search_key, comm, 0);    // do_search_key
      break;
    case (YAC_CREEP):
      pack_size = (size_t)int_pack_size + // type
                  (size_t)int_pack_size;  // creep_distance
      break;
    case (YAC_USER_CALLBACK):
      pack_size = (size_t)int_pack_size + // type
                  yac_string_get_pack_size(
                    "yac_interp_stack_config_get_entry_pack_size",
                    entry->user_callback.func_compute_weights_key, comm, 0);
                 // func_compute_weights_key
      break;
    case (YAC_NEAREST_CORNER_CELLS):
      pack_size = (size_t)int_pack_size + // type
                  (size_t)int_pack_size + // weight_type
                  (size_t)int_pack_size;  // partial_coverage
      break;
    case (YAC_DISTANCE_NEAREST_NEIGHBOR):
      pack_size = (size_t)int_pack_size + // type
                  (size_t)int_pack_size + // weight_type
                  (size_t)int_pack_size + // search_distance_type
                  (size_t)dbl_pack_size + // search_distance (fixed or scale)
                  (size_t)dbl_pack_size;  // scale (gauss or rbf)
      break;
  }

  return pack_size;
}

size_t yac_interp_stack_config_get_pack_size(
  struct yac_interp_stack_config * interp_stack, MPI_Comm comm) {

  int size_pack_size;
  yac_mpi_call(MPI_Pack_size(1, MPI_INT, comm, &size_pack_size), comm);

  size_t config_pack_size = 0;

  for (size_t i = 0; i < interp_stack->size; ++i)
    config_pack_size +=
      yac_interp_stack_config_get_entry_pack_size(
        interp_stack->config + i, comm);

  return (size_t)size_pack_size + config_pack_size;
}

static void yac_interp_stack_config_pack_entry(
  union yac_interp_stack_config_entry * entry,
  void * buffer, int buffer_size, int * position, MPI_Comm comm) {

  int type = (int)(entry->general.type);
  yac_mpi_call(
    MPI_Pack(&type, 1, MPI_INT, buffer, buffer_size, position, comm), comm);

  YAC_ASSERT(
    entry->general.type != YAC_UNDEFINED,
    "ERROR(yac_interp_stack_config_pack_entry): "
    "invalid interpolation type")
  switch (entry->general.type) {
    YAC_UNREACHABLE_DEFAULT(
      "ERROR(yac_interp_stack_config_pack_entry): "
      "invalid interpolation type");
    case (YAC_AVERAGE): {
      int reduction_type = (int)(entry->average.reduction_type);
      yac_mpi_call(
        MPI_Pack(
          &reduction_type, 1, MPI_INT, buffer, buffer_size, position, comm),
        comm);
      yac_mpi_call(
        MPI_Pack(
          &(entry->average.partial_coverage), 1, MPI_INT,
          buffer, buffer_size, position, comm), comm);
      break;
    }
    case (YAC_RADIAL_BASIS_FUNCTION):
    case (YAC_N_NEAREST_NEIGHBOR): {
      YAC_ASSERT(
        entry->n_nearest_neighbor.config.n <= INT_MAX,
        "ERROR(yac_interp_stack_config_pack_entry): "
        "n_nearest_neighbor.config.n bigger than INT_MAX")
      int type = (int)(entry->n_nearest_neighbor.config.type);
      yac_mpi_call(
        MPI_Pack(
          &type, 1, MPI_INT, buffer, buffer_size, position, comm), comm);
      int n = (int)(entry->n_nearest_neighbor.config.n);
      yac_mpi_call(
        MPI_Pack(
          &n, 1, MPI_INT, buffer, buffer_size, position, comm), comm);
      yac_mpi_call(
        MPI_Pack(
          &(entry->n_nearest_neighbor.config.max_search_distance), 1,
          MPI_DOUBLE, buffer, buffer_size, position, comm), comm);
      yac_mpi_call(
        MPI_Pack(
          &(entry->n_nearest_neighbor.config.data.rbf_scale), 1, MPI_DOUBLE,
          buffer, buffer_size, position, comm), comm);
      break;
    }
    case (YAC_CONSERVATIVE): {
      yac_mpi_call(
        MPI_Pack(
          &(entry->conservative.order), 1, MPI_INT,
          buffer, buffer_size, position, comm), comm);
      yac_mpi_call(
        MPI_Pack(
          &(entry->conservative.enforced_conserv), 1, MPI_INT,
          buffer, buffer_size, position, comm), comm);
      yac_mpi_call(
        MPI_Pack(
          &(entry->conservative.partial_coverage), 1, MPI_INT,
          buffer, buffer_size, position, comm), comm);
      int normalisation = (int)(entry->conservative.normalisation);
      yac_mpi_call(
        MPI_Pack(
          &normalisation, 1, MPI_INT, buffer, buffer_size, position, comm),
        comm);
      break;
    }
    case (YAC_SOURCE_TO_TARGET_MAP): {
      yac_interp_spmap_config_pack(
        entry->spmap.default_config, buffer, buffer_size, position, comm);
      yac_spmap_overwrite_configs_pack(
        (struct yac_spmap_overwrite_config const * const *)
          entry->spmap.overwrite_configs,
        buffer, buffer_size, position, comm);
      break;
    }
    case (YAC_FIXED_VALUE): {
      yac_mpi_call(
        MPI_Pack(
          &(entry->fixed.value), 1, MPI_DOUBLE,
          buffer, buffer_size, position, comm), comm);
      break;
    }
    case (YAC_BERNSTEIN_BEZIER):
      break;
    case (YAC_USER_FILE): {
      int on_missing_file = (int)(entry->user_file.on_missing_file);
      yac_mpi_call(
        MPI_Pack(
          &on_missing_file, 1, MPI_INT, buffer, buffer_size, position, comm),
        comm);
      int on_success = (int)(entry->user_file.on_success);
      yac_mpi_call(
        MPI_Pack(
          &on_success, 1, MPI_INT, buffer, buffer_size, position, comm),
        comm);
      yac_string_pack(
        "yac_interp_stack_config_pack_entry",
        entry->user_file.filename, buffer, buffer_size, position, comm, 0);
      break;
    }
    case (YAC_CHECK): {
      yac_string_pack(
        "yac_interp_stack_config_pack_entry",
        entry->check.constructor_key, buffer, buffer_size, position, comm, 0);
      yac_string_pack(
        "yac_interp_stack_config_pack_entry",
        entry->check.do_search_key, buffer, buffer_size, position, comm, 0);
      break;
    }
    case (YAC_CREEP): {
      yac_mpi_call(
        MPI_Pack(
          &(entry->creep.creep_distance), 1, MPI_INT,
          buffer, buffer_size, position, comm), comm);
      break;
    }
    case (YAC_USER_CALLBACK): {
      yac_string_pack(
        "yac_interp_stack_config_pack_entry",
        entry->user_callback.func_compute_weights_key,
        buffer, buffer_size, position, comm, 0);
      break;
    }
    case (YAC_NEAREST_CORNER_CELLS): {
      int weight_type = (int)(entry->nearest_corner_cells.weight_type);
      yac_mpi_call(
        MPI_Pack(
          &weight_type, 1, MPI_INT, buffer, buffer_size, position, comm),
        comm);
      yac_mpi_call(
        MPI_Pack(
          &(entry->nearest_corner_cells.partial_coverage), 1, MPI_INT,
          buffer, buffer_size, position, comm), comm);
      break;
    }
    case (YAC_DISTANCE_NEAREST_NEIGHBOR): {
      int type = (int)(entry->distance_nearest_neighbor.config.type);
      yac_mpi_call(
        MPI_Pack(
          &type, 1, MPI_INT, buffer, buffer_size, position, comm), comm);
      int search_distance_type =
        (int)(entry->distance_nearest_neighbor.config.search_distance_type);
      yac_mpi_call(
        MPI_Pack(
          &search_distance_type, 1, MPI_INT, buffer, buffer_size, position, comm), comm);
      double search_distance_value;
      switch (entry->distance_nearest_neighbor.config.search_distance_type) {
        YAC_UNREACHABLE_DEFAULT(
          "ERROR(yac_interp_stack_config_pack_entry): "
          "invalid search distance type");
        case (YAC_INTERP_DNN_SEARCH_DISTANCE_FIXED):{
          search_distance_value = entry->distance_nearest_neighbor.config.search_distance.fixed;
          break;
        }
        case (YAC_INTERP_DNN_SEARCH_DISTANCE_CELL_AREA):{
          search_distance_value = entry->distance_nearest_neighbor.config.search_distance.scale;
          break;
        }
      }
      yac_mpi_call(
        MPI_Pack(
          &search_distance_value, 1, MPI_DOUBLE, buffer, buffer_size, position, comm),
        comm);
      double scale_value;
      switch (entry->distance_nearest_neighbor.config.type) {
        YAC_UNREACHABLE_DEFAULT(
          "ERROR(yac_interp_stack_config_pack_entry): "
          "invalid weight type");
        case (YAC_INTERP_DNN_WEIGHT_AVG): {__attribute__((fallthrough));}
        case (YAC_INTERP_DNN_WEIGHT_DIST): {
          // Dummy value
          scale_value = YAC_INTERP_DNN_DUMMY_SCALE;
          break;
        }
        case (YAC_INTERP_DNN_WEIGHT_RBF):{
          scale_value = entry->distance_nearest_neighbor.config.scale.rbf;
          break;
        }
        case (YAC_INTERP_DNN_WEIGHT_GAUSS):{
          scale_value = entry->distance_nearest_neighbor.config.scale.gauss;
          break;
        }
      }
      yac_mpi_call(
        MPI_Pack(
          &scale_value, 1, MPI_DOUBLE, buffer, buffer_size, position, comm),
        comm);
      break;
    }
  }
}

void yac_interp_stack_config_pack(
  struct yac_interp_stack_config * interp_stack,
  void * buffer, int buffer_size, int * position, MPI_Comm comm) {

  int stack_size = (int)(interp_stack->size);
  yac_mpi_call(
    MPI_Pack(
      &stack_size, 1, MPI_INT,
      buffer, buffer_size, position, comm), comm);

  for (size_t i = 0; i < interp_stack->size; ++i)
    yac_interp_stack_config_pack_entry(
      interp_stack->config + i, buffer, buffer_size, position, comm);
}

static void yac_interp_stack_config_unpack_n_string(
  void * buffer, int buffer_size, int * position,
  char * string, int max_string_len, MPI_Comm comm) {

  int string_len;
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position, &string_len, 1, MPI_INT, comm), comm);

  YAC_ASSERT(
    string_len >= 0,
    "ERROR(yac_interp_stack_config_unpack_n_string): invalid string length")

  YAC_ASSERT(
    string_len < max_string_len,
    "ERROR(yac_interp_stack_config_unpack_n_string): string length to long")

  if (string_len > 0)
    yac_mpi_call(
      MPI_Unpack(
        buffer, buffer_size, position, string, string_len, MPI_CHAR, comm),
      comm);
  string[string_len] = '\0';
}

static void yac_interp_stack_config_unpack_entry(
  void * buffer, int buffer_size, int * position,
  union yac_interp_stack_config_entry * entry, MPI_Comm comm) {

  int type;
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position, &type, 1, MPI_INT, comm), comm);

  entry->general.type = (enum yac_interpolation_list)type;

  YAC_ASSERT(
    entry->general.type != YAC_UNDEFINED,
    "ERROR(yac_interp_stack_config_unpack_entry): "
    "invalid interpolation type")
  switch (type) {
    YAC_UNREACHABLE_DEFAULT(
      "ERROR(yac_interp_stack_config_unpack_entry): "
      "invalid interpolation type");
    case (YAC_AVERAGE): {
      int reduction_type;
      yac_mpi_call(
        MPI_Unpack(
          buffer, buffer_size, position, &reduction_type, 1, MPI_INT, comm),
        comm);
      entry->average.reduction_type =
        (enum yac_interp_avg_weight_type)reduction_type;
      yac_mpi_call(
        MPI_Unpack(
          buffer, buffer_size, position, &(entry->average.partial_coverage),
          1, MPI_INT, comm), comm);
      break;
    }
    case (YAC_RADIAL_BASIS_FUNCTION):
    case (YAC_N_NEAREST_NEIGHBOR): {
      int type;
      yac_mpi_call(
        MPI_Unpack(
          buffer, buffer_size, position, &type, 1, MPI_INT, comm), comm);
      entry->n_nearest_neighbor.config.type =
        (enum yac_interp_nnn_weight_type)type;
      int n;
      yac_mpi_call(
        MPI_Unpack(
          buffer, buffer_size, position, &n, 1, MPI_INT, comm), comm);
      YAC_ASSERT(
        n >= 0,
        "ERROR(yac_interp_stack_config_unpack_entry): "
        "invalid n_nearest_neighbor.config.n")
      entry->n_nearest_neighbor.config.n = (size_t)n;
      yac_mpi_call(
        MPI_Unpack(
          buffer, buffer_size, position,
          &(entry->n_nearest_neighbor.config.max_search_distance),
          1, MPI_DOUBLE, comm), comm);
      yac_mpi_call(
        MPI_Unpack(
          buffer, buffer_size, position,
          &(entry->n_nearest_neighbor.config.data.rbf_scale),
          1, MPI_DOUBLE, comm), comm);
      break;
    }
    case (YAC_CONSERVATIVE): {
      yac_mpi_call(
        MPI_Unpack(
          buffer, buffer_size, position,
          &(entry->conservative.order), 1, MPI_INT, comm), comm);
      yac_mpi_call(
        MPI_Unpack(
          buffer, buffer_size, position,
          &(entry->conservative.enforced_conserv), 1, MPI_INT, comm), comm);
      yac_mpi_call(
        MPI_Unpack(
          buffer, buffer_size, position,
          &(entry->conservative.partial_coverage), 1, MPI_INT, comm), comm);
      int normalisation;
      yac_mpi_call(
        MPI_Unpack(
          buffer, buffer_size, position, &normalisation, 1, MPI_INT, comm),
        comm);
      entry->conservative.normalisation =
        (enum yac_interp_method_conserv_normalisation)normalisation;
      break;
    }
    case (YAC_SOURCE_TO_TARGET_MAP): {
      yac_interp_spmap_config_unpack(
        buffer, buffer_size, position, &(entry->spmap.default_config), comm);
      yac_spmap_overwrite_configs_unpack(
        buffer, buffer_size, position, &(entry->spmap.overwrite_configs), comm);
      break;
    }
    case (YAC_FIXED_VALUE): {
      yac_mpi_call(
        MPI_Unpack(
          buffer, buffer_size, position,
          &(entry->fixed.value), 1, MPI_DOUBLE, comm), comm);
      break;
    }
    case (YAC_BERNSTEIN_BEZIER):
      break;
    case (YAC_USER_FILE): {
      int on_missing_file;
      yac_mpi_call(
        MPI_Unpack(
          buffer, buffer_size, position, &on_missing_file, 1, MPI_INT, comm),
        comm);
      entry->user_file.on_missing_file =
        (enum yac_interp_file_on_missing_file)on_missing_file;
      int on_success;
      yac_mpi_call(
        MPI_Unpack(
          buffer, buffer_size, position, &on_success, 1, MPI_INT, comm),
        comm);
      entry->user_file.on_success =
        (enum yac_interp_file_on_success)on_success;
      yac_interp_stack_config_unpack_n_string(
        buffer, buffer_size, position,
        entry->user_file.filename, YAC_MAX_FILE_NAME_LENGTH, comm);
      break;
    }
    case (YAC_CHECK): {
      yac_interp_stack_config_unpack_n_string(
        buffer, buffer_size, position,
        entry->check.constructor_key, YAC_MAX_ROUTINE_NAME_LENGTH, comm);
      yac_interp_stack_config_unpack_n_string(
        buffer, buffer_size, position,
        entry->check.do_search_key, YAC_MAX_ROUTINE_NAME_LENGTH, comm);
      break;
    }
    case (YAC_CREEP): {
      yac_mpi_call(
        MPI_Unpack(
          buffer, buffer_size, position,
          &(entry->creep.creep_distance), 1, MPI_INT, comm), comm);
      break;
    }
    case (YAC_USER_CALLBACK): {
      yac_interp_stack_config_unpack_n_string(
        buffer, buffer_size, position,
        entry->user_callback.func_compute_weights_key,
        YAC_MAX_ROUTINE_NAME_LENGTH, comm);
      break;
    }
    case (YAC_NEAREST_CORNER_CELLS): {
      int weight_type;
      yac_mpi_call(
        MPI_Unpack(
          buffer, buffer_size, position, &weight_type, 1, MPI_INT, comm),
        comm);
      entry->nearest_corner_cells.weight_type =
        (enum yac_interp_ncc_weight_type)weight_type;
      yac_mpi_call(
        MPI_Unpack(
          buffer, buffer_size, position,
          &(entry->nearest_corner_cells.partial_coverage),
          1, MPI_INT, comm), comm);
      break;
    }
    case (YAC_DISTANCE_NEAREST_NEIGHBOR): {
      int type;
      yac_mpi_call(
        MPI_Unpack(
          buffer, buffer_size, position, &type, 1, MPI_INT, comm), comm);
      entry->distance_nearest_neighbor.config.type =
        (enum yac_interp_dnn_weight_type)type;
      int search_distance_type;
      yac_mpi_call(
        MPI_Unpack(
          buffer, buffer_size, position, &search_distance_type, 1, MPI_INT, comm),
        comm);
      entry->distance_nearest_neighbor.config.search_distance_type =
        (enum yac_interp_dnn_search_distance_type)search_distance_type;
      double search_distance_value;
      yac_mpi_call(
        MPI_Unpack(
          buffer, buffer_size, position,
          &search_distance_value, 1, MPI_DOUBLE, comm), comm);
      switch (entry->distance_nearest_neighbor.config.search_distance_type) {
        YAC_UNREACHABLE_DEFAULT(
          "ERROR(yac_interp_stack_config_unpack_entry): "
          "invalid search distance type");
        case (YAC_INTERP_DNN_SEARCH_DISTANCE_FIXED):{
          entry->distance_nearest_neighbor.config.search_distance.fixed = search_distance_value;
          break;
        }
        case (YAC_INTERP_DNN_SEARCH_DISTANCE_CELL_AREA):{
          entry->distance_nearest_neighbor.config.search_distance.scale = search_distance_value;
          break;
        }
      }
      double scale_value;
      yac_mpi_call(
        MPI_Unpack(
          buffer, buffer_size, position,
          &scale_value, 1, MPI_DOUBLE, comm), comm);
      switch (entry->distance_nearest_neighbor.config.type) {
        YAC_UNREACHABLE_DEFAULT(
          "ERROR(yac_interp_stack_config_unpack_entry): "
          "invalid weight type");
        case (YAC_INTERP_DNN_WEIGHT_AVG): {__attribute__((fallthrough));}
        case (YAC_INTERP_DNN_WEIGHT_DIST): {
          // to avoid uninitialised data
          entry->distance_nearest_neighbor.config.scale.rbf =
            YAC_INTERP_DNN_DUMMY_SCALE;
          break;
        }
        case (YAC_INTERP_DNN_WEIGHT_RBF):{
          entry->distance_nearest_neighbor.config.scale.rbf = scale_value;
          break;
        }
        case (YAC_INTERP_DNN_WEIGHT_GAUSS):{
          entry->distance_nearest_neighbor.config.scale.gauss = scale_value;
          break;
        }
      }
      break;
    }
  }
}

struct yac_interp_stack_config * yac_interp_stack_config_unpack(
  void * buffer, int buffer_size, int * position, MPI_Comm comm) {

  int stack_size;
  yac_mpi_call(
    MPI_Unpack(
      buffer, buffer_size, position, &stack_size, 1, MPI_INT, comm), comm);

  YAC_ASSERT(
    stack_size >= 0,
    "ERROR(yac_interp_stack_config_unpack_interp_stack): invalid stack size")

  struct yac_interp_stack_config * interp_stack =
    yac_interp_stack_config_new();

  interp_stack->size = (size_t)stack_size;
  interp_stack->config =
    xmalloc((size_t)stack_size * sizeof(*interp_stack->config));

  for (int i = 0; i < stack_size; ++i)
    yac_interp_stack_config_unpack_entry(
      buffer, buffer_size, position, interp_stack->config + (size_t)i, comm);

  return interp_stack;
}

struct yac_interp_stack_config * yac_interp_stack_config_new() {

  struct yac_interp_stack_config * interp_stack_config =
    xmalloc(1 * sizeof(*interp_stack_config));
  interp_stack_config->config = NULL;
  interp_stack_config->size = 0;

  return interp_stack_config;
}

static void yac_interp_stack_config_entry_free(
  union yac_interp_stack_config_entry * entry) {

  if (entry->general.type == YAC_SOURCE_TO_TARGET_MAP) {
    yac_spmap_overwrite_configs_delete(entry->spmap.overwrite_configs);
    yac_interp_spmap_config_delete(entry->spmap.default_config);
  }
}

void yac_interp_stack_config_delete(
  struct yac_interp_stack_config * interp_stack_config) {
  for (size_t i = 0; i < interp_stack_config->size; ++i)
    yac_interp_stack_config_entry_free(interp_stack_config->config + i);
  free(interp_stack_config->config);
  free(interp_stack_config);
}

static union yac_interp_stack_config_entry *
  yac_interp_stack_config_add_entry(
    struct yac_interp_stack_config * interp_stack_config) {

  interp_stack_config->size++;
  interp_stack_config->config =
    xrealloc(
      interp_stack_config->config,
      interp_stack_config->size * sizeof(*(interp_stack_config->config)));

  return interp_stack_config->config + (interp_stack_config->size - 1);
}

void yac_interp_stack_config_add_average(
  struct yac_interp_stack_config * interp_stack_config,
  enum yac_interp_avg_weight_type reduction_type, int partial_coverage) {

  union yac_interp_stack_config_entry * entry =
    yac_interp_stack_config_add_entry(interp_stack_config);

  entry->average.type = YAC_AVERAGE;
  entry->average.reduction_type = reduction_type;
  entry->average.partial_coverage = partial_coverage;
}

void yac_interp_stack_config_add_average_f2c(
  struct yac_interp_stack_config * interp_stack_config,
  int reduction_type, int partial_coverage) {

  YAC_ASSERT(
    (reduction_type == YAC_INTERP_AVG_ARITHMETIC) ||
    (reduction_type == YAC_INTERP_AVG_DIST) ||
    (reduction_type == YAC_INTERP_AVG_BARY),
    "ERROR(yac_interp_stack_config_add_average_f2c): "
    "reduction_type must be one of "
    "YAC_INTERP_AVG_ARITHMETIC/YAC_INTERP_AVG_DIST/YAC_INTERP_AVG_BARY");

  yac_interp_stack_config_add_average(
    interp_stack_config, (enum yac_interp_avg_weight_type)reduction_type,
    partial_coverage);
}

void yac_interp_stack_config_add_ncc(
  struct yac_interp_stack_config * interp_stack_config,
  enum yac_interp_ncc_weight_type weight_type, int partial_coverage) {

  union yac_interp_stack_config_entry * entry =
    yac_interp_stack_config_add_entry(interp_stack_config);

  entry->nearest_corner_cells.type = YAC_NEAREST_CORNER_CELLS;
  entry->nearest_corner_cells.weight_type = weight_type;
  entry->nearest_corner_cells.partial_coverage = partial_coverage;
}

void yac_interp_stack_config_add_ncc_f2c(
  struct yac_interp_stack_config * interp_stack_config,
  int weight_type, int partial_coverage) {

  YAC_ASSERT(
    (weight_type == YAC_INTERP_NCC_AVG) ||
    (weight_type == YAC_INTERP_NCC_DIST),
    "ERROR(yac_interp_stack_config_add_ncc_f2c): "
    "weight_type must be one of "
    "YAC_INTERP_NCC_AVG/YAC_INTERP_NCC_DIST");

  yac_interp_stack_config_add_ncc(
    interp_stack_config, (enum yac_interp_ncc_weight_type)weight_type,
    partial_coverage);
}

void yac_interp_stack_config_add_dnn(
  struct yac_interp_stack_config * interp_stack_config,
  enum yac_interp_dnn_weight_type type,
  enum yac_interp_dnn_search_distance_type search_distance_type,
  double search_distance, double scale) {

  union yac_interp_stack_config_entry * entry =
    yac_interp_stack_config_add_entry(interp_stack_config);

  entry->distance_nearest_neighbor.type = YAC_DISTANCE_NEAREST_NEIGHBOR;
  entry->distance_nearest_neighbor.config.type = type;
  entry->distance_nearest_neighbor.config.search_distance_type = search_distance_type;
  switch (search_distance_type) {
    YAC_UNREACHABLE_DEFAULT(
      "ERROR(yac_interp_stack_config_add_dnn): invalid search distance type");
    case (YAC_INTERP_DNN_SEARCH_DISTANCE_FIXED): {
      entry->distance_nearest_neighbor.config.search_distance.fixed = search_distance;
      break;
    }
    case (YAC_INTERP_DNN_SEARCH_DISTANCE_CELL_AREA): {
      entry->distance_nearest_neighbor.config.search_distance.scale = search_distance;
      break;
    }
  }
  switch (type) {
    YAC_UNREACHABLE_DEFAULT(
      "ERROR(yac_interp_stack_config_add_dnn): invalid weight type");
    case (YAC_INTERP_DNN_WEIGHT_AVG): {__attribute__((fallthrough));}
    case (YAC_INTERP_DNN_WEIGHT_DIST): {
      // to avoid uninitialised data
      entry->distance_nearest_neighbor.config.scale.rbf =
        YAC_INTERP_DNN_DUMMY_SCALE;
      break;
    }
    case (YAC_INTERP_DNN_WEIGHT_RBF): {
      entry->distance_nearest_neighbor.config.scale.rbf = scale;
      break;
    }
    case (YAC_INTERP_DNN_WEIGHT_GAUSS): {
      entry->distance_nearest_neighbor.config.scale.gauss = scale;
      break;
    }
  }
}

void yac_interp_stack_config_add_dnn_f2c(
  struct yac_interp_stack_config * interp_stack_config,
  int type, int search_distance_type, double search_distance, double scale) {

  YAC_ASSERT(
    (type == YAC_INTERP_DNN_WEIGHT_AVG) ||
    (type == YAC_INTERP_DNN_WEIGHT_DIST) ||
    (type == YAC_INTERP_DNN_WEIGHT_GAUSS) ||
    (type == YAC_INTERP_DNN_WEIGHT_RBF),
    "ERROR(yac_interp_stack_config_add_dnn_f2c): "
    "type must be one of YAC_INTERP_DNN_WEIGHT_AVG/YAC_INTERP_DNN_WEIGHT_DIST/"
    "YAC_INTERP_DNN_WEIGHT_GAUSS/YAC_INTERP_DNN_WEIGHT_RBF.")

  YAC_ASSERT(
    (search_distance_type == YAC_INTERP_DNN_SEARCH_DISTANCE_FIXED) ||
    (search_distance_type == YAC_INTERP_DNN_SEARCH_DISTANCE_CELL_AREA),
    "ERROR(yac_interp_stack_config_add_dnn_f2c): "
    "search_distance_type must be one of "
    "YAC_INTERP_DNN_SEARCH_DISTANCE_FIXED/YAC_INTERP_DNN_SEARCH_DISTANCE_CELL_AREA.")

  yac_interp_stack_config_add_dnn(
    interp_stack_config, (enum yac_interp_dnn_weight_type)type,
    (enum yac_interp_dnn_search_distance_type)search_distance_type, search_distance, scale);
}

void yac_interp_stack_config_add_nnn(
  struct yac_interp_stack_config * interp_stack_config,
  enum yac_interp_nnn_weight_type type, size_t n,
  double max_search_distance, double scale) {

  union yac_interp_stack_config_entry * entry =
    yac_interp_stack_config_add_entry(interp_stack_config);

  if (type == YAC_INTERP_NNN_RBF) {
    entry->radial_basis_function.type = YAC_RADIAL_BASIS_FUNCTION;
    entry->radial_basis_function.config =
      (struct yac_interp_method_nnn_config){
        .type = YAC_INTERP_NNN_RBF, .n = n,
        .max_search_distance = max_search_distance,
        .data.rbf_scale = scale};
  } else {
    entry->n_nearest_neighbor.type = YAC_N_NEAREST_NEIGHBOR;
    entry->n_nearest_neighbor.config =
      (struct yac_interp_method_nnn_config){
        .type = type, .n = n, .max_search_distance = max_search_distance,
        .data.rbf_scale = scale};
  }
}

void yac_interp_stack_config_add_rbf(
  struct yac_interp_stack_config * interp_stack_config,
  size_t n, double max_search_distance, double scale) {

  yac_interp_stack_config_add_nnn(
    interp_stack_config, YAC_INTERP_NNN_RBF, n, max_search_distance, scale);
}
void yac_interp_stack_config_add_nnn_f2c(
  struct yac_interp_stack_config * interp_stack_config,
  int type, size_t n, double max_search_distance, double scale) {

  YAC_ASSERT(
    (type == YAC_INTERP_NNN_AVG) ||
    (type == YAC_INTERP_NNN_DIST) ||
    (type == YAC_INTERP_NNN_GAUSS) ||
    (type == YAC_INTERP_NNN_RBF) ||
    (type == YAC_INTERP_NNN_ZERO),
    "ERROR(yac_interp_stack_config_add_nnn_f2c): "
    "type must be one of YAC_INTERP_NNN_AVG/YAC_INTERP_NNN_DIST/"
    "YAC_INTERP_NNN_GAUSS/YAC_INTERP_NNN_RBF/YAC_INTERP_NNN_ZERO.")

  yac_interp_stack_config_add_nnn(
    interp_stack_config, (enum yac_interp_nnn_weight_type)type, n,
    max_search_distance, scale);
}

void yac_interp_stack_config_add_conservative(
  struct yac_interp_stack_config * interp_stack_config,
  int order, int enforced_conserv, int partial_coverage,
  enum yac_interp_method_conserv_normalisation normalisation) {

  union yac_interp_stack_config_entry * entry =
    yac_interp_stack_config_add_entry(interp_stack_config);

  YAC_ASSERT_F(
    (order == 1) || (order == 2),
    "ERROR(yac_interp_stack_config_add_conservative): "
    "order must be 1 (first order) or 2 (second order), got %d", order)

  entry->conservative.type = YAC_CONSERVATIVE;
  entry->conservative.order = order;
  entry->conservative.enforced_conserv = enforced_conserv;
  entry->conservative.partial_coverage = partial_coverage;
  entry->conservative.normalisation = normalisation;
}

void yac_interp_stack_config_add_conservative_f2c(
  struct yac_interp_stack_config * interp_stack_config,
  int order, int enforced_conserv, int partial_coverage,
  int normalisation) {

  YAC_ASSERT(
    (normalisation == YAC_INTERP_CONSERV_DESTAREA) ||
    (normalisation == YAC_INTERP_CONSERV_FRACAREA),
    "ERROR(yac_interp_stack_config_add_conservative_f2c): "
    "type must be one of "
    "YAC_INTERP_CONSERV_DESTAREA/YAC_INTERP_CONSERV_FRACAREA.")

  yac_interp_stack_config_add_conservative(
    interp_stack_config, order, enforced_conserv, partial_coverage,
    (enum yac_interp_method_conserv_normalisation)normalisation);
}

static struct yac_spmap_cell_area_config * generate_spmap_cell_area_config(
  double sphere_radius, char const * filename,
  char const * varname, int min_global_id, char const * type) {

  YAC_ASSERT_F(
    (sphere_radius == 0.0) ||
    ((sphere_radius != 0.0) &&
     ((filename == NULL) && (varname == NULL))),
    "ERROR(generate_spmap_cell_area_config): "
    "%s sphere_radius != 0.0, but filename and varname are not NULL", type);
  YAC_ASSERT_F(
    (sphere_radius != 0.0) ||
    ((sphere_radius == 0.0) &&
     ((filename != NULL) && (strlen(filename) > 0) && (filename[0] != '\0') &&
      (varname != NULL) && (strlen(varname) > 0) && (varname[0] != '\0'))),
    "ERROR(generate_spmap_cell_area_config): "
    "%s sphere_radius == 0.0, but filename and/or varname are invalid", type);

  return
    (sphere_radius != 0.0)?
      yac_spmap_cell_area_config_yac_new(sphere_radius):
      yac_spmap_cell_area_config_file_new(filename, varname, min_global_id);
}

static void yac_interp_stack_config_add_spmap_ext_(
  struct yac_interp_stack_config * interp_stack_config,
  struct yac_interp_spmap_config * default_config,
  struct yac_spmap_overwrite_config ** overwrite_configs) {

  union yac_interp_stack_config_entry * entry =
    yac_interp_stack_config_add_entry(interp_stack_config);

  entry->spmap.type = YAC_SOURCE_TO_TARGET_MAP;
  entry->spmap.default_config = default_config;
  entry->spmap.overwrite_configs = overwrite_configs;
}

void yac_interp_stack_config_add_spmap_ext(
  struct yac_interp_stack_config * interp_stack_config,
  struct yac_interp_spmap_config * default_config,
  struct yac_spmap_overwrite_config ** overwrite_configs) {

  yac_interp_stack_config_add_spmap_ext_(
    interp_stack_config,
    yac_interp_spmap_config_copy(default_config),
    yac_spmap_overwrite_configs_copy(
      (struct yac_spmap_overwrite_config const * const *)
        overwrite_configs));
}

void yac_interp_stack_config_add_spmap(
  struct yac_interp_stack_config * interp_stack_config,
  double spread_distance, double max_search_distance,
  enum yac_interp_spmap_weight_type weight_type,
  enum yac_interp_spmap_scale_type scale_type,
  double src_sphere_radius, char const * src_filename,
  char const * src_varname, int src_min_global_id,
  double tgt_sphere_radius, char const * tgt_filename,
  char const * tgt_varname, int tgt_min_global_id) {

  struct yac_spmap_cell_area_config * src_cell_area_config =
    generate_spmap_cell_area_config(
      src_sphere_radius, src_filename, src_varname,
      src_min_global_id, "source");
  struct yac_spmap_cell_area_config * tgt_cell_area_config =
    generate_spmap_cell_area_config(
      tgt_sphere_radius, tgt_filename, tgt_varname,
      tgt_min_global_id, "target");
  struct yac_spmap_scale_config * scale_config =
    yac_spmap_scale_config_new(
      scale_type, src_cell_area_config, tgt_cell_area_config);
  struct yac_interp_spmap_config * default_config =
    yac_interp_spmap_config_new(
      spread_distance, max_search_distance, weight_type, scale_config);

  yac_spmap_scale_config_delete(scale_config);
  yac_spmap_cell_area_config_delete(src_cell_area_config);
  yac_spmap_cell_area_config_delete(tgt_cell_area_config);

  struct yac_spmap_overwrite_config ** overwrite_configs = NULL;

  yac_interp_stack_config_add_spmap_ext_(
    interp_stack_config, default_config, overwrite_configs);
}

void yac_interp_stack_config_add_spmap_f2c(
  struct yac_interp_stack_config * interp_stack_config,
  double spread_distance, double max_search_distance,
  int weight_type, int scale_type,
  double src_sphere_radius, char const * src_filename,
  char const * src_varname, int src_min_global_id,
  double tgt_sphere_radius, char const * tgt_filename,
  char const * tgt_varname, int tgt_min_global_id) {

  YAC_ASSERT(
    (weight_type == YAC_INTERP_SPMAP_AVG) ||
    (weight_type == YAC_INTERP_SPMAP_DIST),
    "ERROR(yac_interp_stack_config_add_spmap_f2c): "
    "weight_type must be one of "
    "YAC_INTERP_SPMAP_AVG/YAC_INTERP_SPMAP_DIST.")

  YAC_ASSERT(
    (scale_type == YAC_INTERP_SPMAP_NONE) ||
    (scale_type == YAC_INTERP_SPMAP_SRCAREA) ||
    (scale_type == YAC_INTERP_SPMAP_INVTGTAREA) ||
    (scale_type == YAC_INTERP_SPMAP_FRACAREA),
    "ERROR(yac_interp_stack_config_add_spmap_f2c): "
    "scale_type must be one of "
    "YAC_INTERP_SPMAP_NONE/YAC_INTERP_SPMAP_SRCAREA/"
    "YAC_INTERP_SPMAP_INVTGTAREA/YAC_INTERP_SPMAP_FRACAREA.")

  if (src_filename && (src_filename[0] == '\0')) src_filename = NULL;
  if (src_varname && (src_varname[0] == '\0')) src_varname = NULL;
  if (tgt_filename && (tgt_filename[0] == '\0')) tgt_filename = NULL;
  if (tgt_varname && (tgt_varname[0] == '\0')) tgt_varname = NULL;

  yac_interp_stack_config_add_spmap(
    interp_stack_config, spread_distance, max_search_distance,
    (enum yac_interp_spmap_weight_type)weight_type,
    (enum yac_interp_spmap_scale_type)scale_type,
    src_sphere_radius, src_filename, src_varname, src_min_global_id,
    tgt_sphere_radius, tgt_filename, tgt_varname, tgt_min_global_id);
}

void yac_interp_stack_config_add_hcsbb(
  struct yac_interp_stack_config * interp_stack_config) {

  union yac_interp_stack_config_entry * entry =
    yac_interp_stack_config_add_entry(interp_stack_config);

  entry->hcsbb.type = YAC_BERNSTEIN_BEZIER;
}

static void check_string(
  char const * string, char const * file, int line, char const * routine,
  char const * variable) {

  YAC_ASSERT_F(
    string != NULL, "ERROR(%s:%d:%s): %s is NULL",
    file, line, routine, variable)
  YAC_ASSERT_F(
    strlen(string) < YAC_MAX_FILE_NAME_LENGTH,
    "ERROR(%s:%d:%s): %s is too long", file, line, routine, variable)
}

void yac_interp_stack_config_add_user_file(
  struct yac_interp_stack_config * interp_stack_config,
  char const * filename,
  enum yac_interp_file_on_missing_file on_missing_file,
  enum yac_interp_file_on_success on_success) {

  check_string(
    filename, __FILE__, __LINE__,
    "yac_interp_stack_config_add_user_file", "filename");

  union yac_interp_stack_config_entry * entry =
    yac_interp_stack_config_add_entry(interp_stack_config);

  entry->user_file.type = YAC_USER_FILE;
  entry->user_file.on_missing_file = on_missing_file;
  entry->user_file.on_success = on_success;
  strcpy(entry->user_file.filename, filename);
}

void yac_interp_stack_config_add_user_file_f2c(
  struct yac_interp_stack_config * interp_stack_config,
  char const * filename, int on_missing_file, int on_success) {

  if (filename && (filename[0] == '\0')) filename = NULL;
  YAC_ASSERT(
    (on_missing_file == YAC_INTERP_FILE_MISSING_ERROR) ||
    (on_missing_file == YAC_INTERP_FILE_MISSING_CONT),
    "ERROR(yac_interp_stack_config_add_user_file_f2c): "
    "on_missing_file must be one of "
    "YAC_INTERP_FILE_MISSING_ERROR/YAC_INTERP_FILE_MISSING_CONT.")
  YAC_ASSERT(
    (on_success == YAC_INTERP_FILE_SUCCESS_STOP) ||
    (on_success == YAC_INTERP_FILE_SUCCESS_CONT),
    "ERROR(yac_interp_stack_config_add_user_file_f2c): "
    "on_success must be one of "
    "YAC_INTERP_FILE_SUCCESS_STOP/YAC_INTERP_FILE_SUCCESS_CONT.")

  yac_interp_stack_config_add_user_file(
    interp_stack_config, filename,
    (enum yac_interp_file_on_missing_file)on_missing_file,
    (enum yac_interp_file_on_success)on_success);
}

void yac_interp_stack_config_add_fixed(
  struct yac_interp_stack_config * interp_stack_config, double value) {

  union yac_interp_stack_config_entry * entry =
    yac_interp_stack_config_add_entry(interp_stack_config);

  entry->fixed.type = YAC_FIXED_VALUE;
  entry->fixed.value = value;
}

void yac_interp_stack_config_add_check(
  struct yac_interp_stack_config * interp_stack_config,
  char const * constructor_key, char const * do_search_key) {

  YAC_ASSERT_F(
    !constructor_key || strlen(constructor_key) < YAC_MAX_ROUTINE_NAME_LENGTH,
    "ERROR(yac_interp_stack_config_add_check): "
    "constructor_key name \"%s\" is too long "
    "(has to be smaller than %d)", constructor_key, YAC_MAX_ROUTINE_NAME_LENGTH);
  YAC_ASSERT_F(
    !do_search_key || strlen(do_search_key) < YAC_MAX_ROUTINE_NAME_LENGTH,
    "ERROR(yac_interp_stack_config_add_check): "
    "do_search_key name \"%s\" is too long "
    "(has to be smaller than %d)", do_search_key, YAC_MAX_ROUTINE_NAME_LENGTH);

  union yac_interp_stack_config_entry * entry =
    yac_interp_stack_config_add_entry(interp_stack_config);

  entry->check.type = YAC_CHECK;
  if (constructor_key) {
    strcpy(entry->check.constructor_key, constructor_key);
  } else {
    memset(entry->check.constructor_key, '\0',
           sizeof(entry->check.constructor_key));
  }
  if (do_search_key) {
    strcpy(entry->check.do_search_key, do_search_key);
  } else {
    memset(entry->check.do_search_key, '\0',
           sizeof(entry->check.do_search_key));
  }
}

void yac_interp_stack_config_add_creep(
  struct yac_interp_stack_config * interp_stack_config, int creep_distance) {

  union yac_interp_stack_config_entry * entry =
    yac_interp_stack_config_add_entry(interp_stack_config);

  entry->creep.type = YAC_CREEP;
  entry->creep.creep_distance = creep_distance;
}

void yac_interp_stack_config_add_user_callback(
  struct yac_interp_stack_config * interp_stack_config,
  char const * func_compute_weights_key) {

  check_string(
    func_compute_weights_key, __FILE__, __LINE__,
    "yac_interp_stack_config_add_user_callback",
    "func_compute_weights_key");

  union yac_interp_stack_config_entry * entry =
    yac_interp_stack_config_add_entry(interp_stack_config);

  entry->user_callback.type = YAC_USER_CALLBACK;
  strcpy(
    entry->user_callback.func_compute_weights_key, func_compute_weights_key);
}

size_t yac_interp_stack_config_get_size(
  struct yac_interp_stack_config * interp_stack) {

  return interp_stack->size;
}

union yac_interp_stack_config_entry const *
  yac_interp_stack_config_get_entry(
    struct yac_interp_stack_config * interp_stack,
    size_t interp_stack_idx) {

  YAC_ASSERT(
    interp_stack_idx < interp_stack->size,
    "ERROR(yac_interp_stack_config_get_entry): "
    "invalid interpolation stack index");

  return interp_stack->config + interp_stack_idx;
}


enum yac_interpolation_list yac_interp_stack_config_entry_get_type(
  union yac_interp_stack_config_entry const * interp_stack_entry) {

  return interp_stack_entry->general.type;
}

void yac_interp_stack_config_entry_get_average(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  enum yac_interp_avg_weight_type * reduction_type,
  int * partial_coverage) {

  YAC_ASSERT(
    interp_stack_entry->general.type == YAC_AVERAGE,
    "ERROR(yac_interp_stack_config_entry_get_average): "
    "wrong interpolation stack entry type");

  *reduction_type = interp_stack_entry->average.reduction_type;
  *partial_coverage = interp_stack_entry->average.partial_coverage;
}

void yac_interp_stack_config_entry_get_ncc(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  enum yac_interp_ncc_weight_type * type, int * partial_coverage) {

  YAC_ASSERT(
    (interp_stack_entry->general.type == YAC_NEAREST_CORNER_CELLS),
    "ERROR(yac_interp_stack_config_entry_get_ncc): "
    "wrong interpolation stack entry type");

  *type = interp_stack_entry->nearest_corner_cells.weight_type;
  *partial_coverage =
    interp_stack_entry->nearest_corner_cells.partial_coverage;
}

void yac_interp_stack_config_entry_get_dnn(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  enum yac_interp_dnn_weight_type * type,
  enum yac_interp_dnn_search_distance_type * search_distance_type,
  double * search_distance, double * scale) {

  YAC_ASSERT(
    (interp_stack_entry->general.type == YAC_DISTANCE_NEAREST_NEIGHBOR),
    "ERROR(yac_interp_stack_config_entry_get_dnn): "
    "wrong interpolation stack entry type");

  *type = interp_stack_entry->distance_nearest_neighbor.config.type;
  *search_distance_type = interp_stack_entry->distance_nearest_neighbor.config.search_distance_type;
  switch (*search_distance_type) {
    YAC_UNREACHABLE_DEFAULT(
      "ERROR(yac_interp_stack_config_entry_get_dnn): "
      "invalid search distance type");
    case (YAC_INTERP_DNN_SEARCH_DISTANCE_FIXED):{
      *search_distance = interp_stack_entry->distance_nearest_neighbor.config.search_distance.fixed;
      break;
    }
    case (YAC_INTERP_DNN_SEARCH_DISTANCE_CELL_AREA):{
      *search_distance = interp_stack_entry->distance_nearest_neighbor.config.search_distance.scale;
      break;
    }
  }
  switch (*type) {
    YAC_UNREACHABLE_DEFAULT(
      "ERROR(yac_interp_stack_config_entry_get_dnn): "
      "invalid weight type");
    case (YAC_INTERP_DNN_WEIGHT_AVG): {__attribute__((fallthrough));}
    case (YAC_INTERP_DNN_WEIGHT_DIST): {
      *scale = YAC_INTERP_DNN_DUMMY_SCALE;
      break;
    }
    case (YAC_INTERP_DNN_WEIGHT_RBF):{
      *scale = interp_stack_entry->distance_nearest_neighbor.config.scale.rbf;
      break;
    }
    case (YAC_INTERP_DNN_WEIGHT_GAUSS):{
      *scale = interp_stack_entry->distance_nearest_neighbor.config.scale.gauss;
      break;
    }
  }
}

void yac_interp_stack_config_entry_get_nnn(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  enum yac_interp_nnn_weight_type * type, size_t * n,
  double * max_search_distance, double * scale) {

  YAC_ASSERT(
    (interp_stack_entry->general.type == YAC_N_NEAREST_NEIGHBOR) ||
    (interp_stack_entry->general.type == YAC_RADIAL_BASIS_FUNCTION),
    "ERROR(yac_interp_stack_config_entry_get_nnn): "
    "wrong interpolation stack entry type");

  *type = interp_stack_entry->n_nearest_neighbor.config.type;
  *n = interp_stack_entry->n_nearest_neighbor.config.n;
  *max_search_distance =
    interp_stack_entry->n_nearest_neighbor.config.max_search_distance;
  *scale = interp_stack_entry->n_nearest_neighbor.config.data.rbf_scale;
}

void yac_interp_stack_config_entry_get_rbf(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  size_t * n, double * max_search_distance, double * scale) {

  YAC_ASSERT(
    (interp_stack_entry->general.type == YAC_RADIAL_BASIS_FUNCTION),
    "ERROR(yac_interp_stack_config_entry_get_rbf): "
    "wrong interpolation stack entry type");

  *n = interp_stack_entry->radial_basis_function.config.n;
  *max_search_distance =
    interp_stack_entry->radial_basis_function.config.max_search_distance;
  *scale = interp_stack_entry->radial_basis_function.config.data.rbf_scale;
}

void yac_interp_stack_config_entry_get_conservative(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  int * order, int * enforced_conserv, int * partial_coverage,
  enum yac_interp_method_conserv_normalisation * normalisation) {

  YAC_ASSERT(
    interp_stack_entry->general.type == YAC_CONSERVATIVE,
    "ERROR(yac_interp_stack_config_entry_get_conservative): "
    "wrong interpolation stack entry type");

  *order = interp_stack_entry->conservative.order;
  *enforced_conserv = interp_stack_entry->conservative.enforced_conserv;
  *partial_coverage = interp_stack_entry->conservative.partial_coverage;
  *normalisation = interp_stack_entry->conservative.normalisation;
}

void yac_interp_stack_config_entry_get_spmap_ext(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  struct yac_interp_spmap_config const ** default_config,
  struct yac_spmap_overwrite_config const *** overwrite_configs) {

  YAC_ASSERT(
    interp_stack_entry->general.type == YAC_SOURCE_TO_TARGET_MAP,
    "ERROR(yac_interp_stack_config_entry_get_spmap_ext): "
    "wrong interpolation stack entry type");

  *default_config =
    (struct yac_interp_spmap_config const *)
      interp_stack_entry->spmap.default_config;
  *overwrite_configs =
    (struct yac_spmap_overwrite_config const **)
      interp_stack_entry->spmap.overwrite_configs;
}

static void yac_interp_stack_config_entry_get_spmap_cell_area_config(
  struct yac_spmap_cell_area_config const * config, double * sphere_radius,
  char const ** filename, char const ** varname, int * min_global_id,
  char const * desc) {

  enum yac_interp_spmap_cell_area_provider type =
    yac_spmap_cell_area_config_get_type(config);

  switch(type) {
    YAC_UNREACHABLE_DEFAULT_F(
      "ERROR(yac_interp_stack_config_entry_get_spmap_cell_area_config): "
      "invalid cell area configuration type (%s)", desc);
    case(YAC_INTERP_SPMAP_CELL_AREA_FILE): {
      *sphere_radius = YAC_INTERP_SPMAP_SPHERE_RADIUS_DEFAULT;
      *filename = yac_spmap_cell_area_config_get_filename(config);
      *varname = yac_spmap_cell_area_config_get_varname(config);
      *min_global_id =
        (int)yac_spmap_cell_area_config_get_min_global_id(config);
      break;
    }
    case(YAC_INTERP_SPMAP_CELL_AREA_YAC): {
      *sphere_radius = yac_spmap_cell_area_config_get_sphere_radius(config);
      *filename = YAC_INTERP_SPMAP_FILENAME_DEFAULT;
      *varname = YAC_INTERP_SPMAP_VARNAME_DEFAULT;
      *min_global_id = YAC_INTERP_SPMAP_MIN_GLOBAL_ID_DEFAULT;
      break;
    }
  }
}

void yac_interp_stack_config_entry_get_spmap(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  double * spread_distance, double * max_search_distance,
  enum yac_interp_spmap_weight_type * weight_type,
  enum yac_interp_spmap_scale_type * scale_type,
  double * src_sphere_radius, char const ** src_filename,
  char const ** src_varname, int * src_min_global_id,
  double * tgt_sphere_radius, char const ** tgt_filename,
  char const ** tgt_varname, int * tgt_min_global_id) {

  YAC_ASSERT(
    interp_stack_entry->general.type == YAC_SOURCE_TO_TARGET_MAP,
    "ERROR(yac_interp_stack_config_entry_get_spmap): "
    "wrong interpolation stack entry type");

  YAC_ASSERT(
    (interp_stack_entry->spmap.overwrite_configs == NULL) ||
    (interp_stack_entry->spmap.overwrite_configs[0] == NULL),
    "ERROR(yac_interp_stack_config_entry_get_spmap): "
    "contains overwrite configurations, use "
    "yac_interp_stack_config_entry_get_spmap_ext instead");


  *spread_distance =
    yac_interp_spmap_config_get_spread_distance(
      interp_stack_entry->spmap.default_config);
  *max_search_distance =
    yac_interp_spmap_config_get_max_search_distance(
      interp_stack_entry->spmap.default_config);
  *weight_type =
    yac_interp_spmap_config_get_weight_type(
      interp_stack_entry->spmap.default_config);
  struct yac_spmap_scale_config const * scale_config =
    yac_interp_spmap_config_get_scale_config(
      interp_stack_entry->spmap.default_config);
  *scale_type = yac_spmap_scale_config_get_type(scale_config);
  yac_interp_stack_config_entry_get_spmap_cell_area_config(
    yac_spmap_scale_config_get_src_cell_area_config(scale_config),
    src_sphere_radius, src_filename, src_varname, src_min_global_id,
    "source");
  yac_interp_stack_config_entry_get_spmap_cell_area_config(
    yac_spmap_scale_config_get_tgt_cell_area_config(scale_config),
    tgt_sphere_radius, tgt_filename, tgt_varname, tgt_min_global_id,
    "target");
}

void yac_interp_stack_config_entry_get_user_file(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  char const ** filename,
  enum yac_interp_file_on_missing_file * on_missing_file,
  enum yac_interp_file_on_success * on_success) {

  YAC_ASSERT(
    interp_stack_entry->general.type == YAC_USER_FILE,
    "ERROR(yac_interp_stack_config_entry_get_user_file): "
    "wrong interpolation stack entry type");

  *filename = interp_stack_entry->user_file.filename;
  *on_missing_file = interp_stack_entry->user_file.on_missing_file;
  *on_success = interp_stack_entry->user_file.on_success;
}

void yac_interp_stack_config_entry_get_fixed(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  double * value) {

  YAC_ASSERT(
    interp_stack_entry->general.type == YAC_FIXED_VALUE,
    "ERROR(yac_interp_stack_config_entry_get_fixed): "
    "wrong interpolation stack entry type");

  *value = interp_stack_entry->fixed.value;
}

void yac_interp_stack_config_entry_get_check(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  char const ** constructor_key, char const ** do_search_key) {

  YAC_ASSERT(
    interp_stack_entry->general.type == YAC_CHECK,
    "ERROR(yac_interp_stack_config_entry_get_check): "
    "wrong interpolation stack entry type");

  *constructor_key = interp_stack_entry->check.constructor_key;
  *do_search_key = interp_stack_entry->check.do_search_key;
}

void yac_interp_stack_config_entry_get_creep(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  int * creep_distance) {

  YAC_ASSERT(
    interp_stack_entry->general.type == YAC_CREEP,
    "ERROR(yac_interp_stack_config_entry_get_creep): "
    "wrong interpolation stack entry type");

  *creep_distance = interp_stack_entry->creep.creep_distance;
}

void yac_interp_stack_config_entry_get_user_callback(
  union yac_interp_stack_config_entry const * interp_stack_entry,
  char const ** func_compute_weights_key) {

  YAC_ASSERT(
    interp_stack_entry->general.type == YAC_USER_CALLBACK,
    "ERROR(yac_interp_stack_config_entry_get_user_callback): "
    "wrong interpolation stack entry type");

  *func_compute_weights_key =
    interp_stack_entry->user_callback.func_compute_weights_key;
}
